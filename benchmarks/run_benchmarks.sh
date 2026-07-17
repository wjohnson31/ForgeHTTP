#!/usr/bin/env bash
set -euo pipefail
binary="${1:-./build/forgehttp}"
mkdir -p benchmarks/results
for mode in thread-per-connection epoll; do
  "$binary" --mode "$mode" --port 8080 --root public --workers 4 --log-level error &
  pid=$!
  trap 'kill -TERM "$pid" 2>/dev/null || true' EXIT
  sleep 1
  for connections in 1 10 100 500 1000; do
    wrk -t8 -c"$connections" -d10s --latency http://127.0.0.1:8080/1kb.txt > "benchmarks/results/${mode}-${connections}.txt"
  done
  kill -TERM "$pid"
  wait "$pid"
  trap - EXIT
done
