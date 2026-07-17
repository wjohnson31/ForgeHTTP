# Benchmark report

This file is a reproducible-results template. Do not fill it with performance claims until measurements are collected on the target Linux host.

## Environment

- CPU, cores, RAM:
- Kernel and distribution:
- Compiler and flags:
- File-descriptor limits:
- `wrk`, `perf`, and `pidstat` versions:

## Method

Run both modes against identical generated 1 KiB, 100 KiB, and 10 MiB files plus `/health`. Disable access logging, repeat each workload at least five times, and report variation. Test concurrency 1, 10, 100, 500, 1,000, and 5,000 only when system limits safely allow it.

## Results

Record requests/s, MB/s, p50/p95/p99/max latency, failures, CPU, RSS, threads, voluntary/involuntary context switches, open descriptors, and system calls. Store raw tool output under `benchmarks/results/` and add a flame graph or equivalent performance profile before making conclusions.

## Interpretation

Identify the first concurrency where the baseline materially degrades, then relate changes to thread count, memory, scheduler activity, CPU, and tail latency. Note surprising results and avoid treating an epoll victory as an acceptance criterion.
