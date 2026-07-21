# ForgeHTTP

ForgeHTTP is a Linux-only HTTP/1.1 server written in C++20 directly on POSIX sockets. It includes a correctness-oriented thread-per-connection baseline and a multithreaded, level-triggered `epoll` implementation with one event loop per worker.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Sanitizer builds are separate:

```bash
cmake -S . -B build-asan -DFORGEHTTP_ASAN=ON
cmake -S . -B build-tsan -DFORGEHTTP_TSAN=ON
```

On non-Linux systems CMake builds the portable parser/core tests only, because the server deliberately depends on `epoll`, `eventfd`, `accept4`, and Linux `sendfile`.

## Docker

Build and run the Linux server from macOS or any Docker host:

```bash
docker compose up --build
```

Then open `http://localhost:8080/` or check `http://localhost:8080/health`.

Override server flags with `command`, for example:

```bash
docker compose run --rm --service-ports forgehttp --mode thread-per-connection --port 8080 --root /app/public --host 0.0.0.0
```

## Run

```bash
./build/forgehttp --mode epoll --workers 4 --port 8080 --root ./public
./build/forgehttp --mode thread-per-connection --port 8080 --root ./public
```

Supported options include `--host`, `--port`, `--root`, `--workers`, `--max-connections`, `--idle-timeout-ms`, `--max-header-bytes`, `--mode`, and `--log-level`.

The server supports `GET`, `HEAD`, keep-alive (100 requests maximum), `/health`, Prometheus-style `/metrics`, secure static-file lookup relative to an opened document root, MIME types, `sendfile`, defensive parser limits, per-worker token buckets, idle timeouts, and SIGINT/SIGTERM draining.

## Test and benchmark

```bash
./tests/integration/smoke.sh ./build/forgehttp
./benchmarks/generate_files.sh
./benchmarks/run_benchmarks.sh ./build/forgehttp
```

The benchmark script intentionally records raw `wrk` output rather than claiming that either concurrency model always wins. Run it on the same otherwise-idle Linux host, increase file-descriptor limits carefully, and capture `perf stat`, `pidstat`, RSS, thread count, and context switches alongside each run.

See [architecture](docs/architecture.md), [protocol support](docs/protocol-support.md), and the [benchmark report template](docs/benchmark-report.md).
