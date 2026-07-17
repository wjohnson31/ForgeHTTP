# Architecture

Both modes share the incremental parser, response serialization, routing/static-file preparation, metrics, and configuration layers.

The baseline accepts a socket and starts one joining thread. That thread owns the connection, reads complete requests incrementally, sends headers and dynamic bodies, and uses `sendfile` for regular files.

The epoll mode has one acceptor and a fixed set of workers. Accepted nonblocking descriptors are assigned round-robin through mutex-protected queues and workers are woken with `eventfd`. Every worker owns an epoll descriptor, token-bucket map, and all connection state registered with that descriptor. No other thread mutates those connection objects.

Connections move through reading, header writing, body writing, file sending, and closing states. Level-triggered readiness and retained offsets handle partial operations. Workers periodically scan their local connections for idle timeouts. A signal-safe atomic flag stops acceptance; worker wakeups initiate draining and cleanup.

Static paths are percent-decoded and split into components. Dot components are rejected. Each component is opened relative to the already-open directory descriptor with `openat`, `O_NOFOLLOW`, and directory constraints, preventing traversal and symlink escape.
