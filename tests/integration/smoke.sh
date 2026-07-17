#!/usr/bin/env bash
set -euo pipefail
binary="${1:-./build/forgehttp}"
port="${PORT:-18080}"
"$binary" --mode epoll --port "$port" --root public --workers 2 --log-level error &
pid=$!
trap 'kill -TERM "$pid" 2>/dev/null || true' EXIT
sleep 0.3
test "$(curl -fsS "http://127.0.0.1:$port/health")" = '{"status":"ok"}'
curl -fsSI "http://127.0.0.1:$port/index.html" | grep -q '200 OK'
test "$(curl -sS -o /dev/null -w '%{http_code}' "http://127.0.0.1:$port/missing")" = 404
test "$(curl -sS -o /dev/null -w '%{http_code}' "http://127.0.0.1:$port/%2e%2e/etc/passwd")" = 403
kill -TERM "$pid"
wait "$pid"
trap - EXIT
