# Protocol support

ForgeHTTP implements the HTTP/1.1 subset required for static serving: `GET`, `HEAD`, mandatory `Host`, case-insensitive field names, sequential persistent requests, and `Connection: close`.

Request lines are limited to 8 KiB, targets to 4 KiB, total headers to a configurable 32 KiB default, and fields to 100. Nonzero request bodies and transfer encodings are rejected because the MVP has no body-bearing methods. Unsupported methods return 405 with `Allow`; unsupported versions return 505.

Responses always include a status line, content type, content length, and connection decision. Implemented error classes include 400, 403, 404, 405, 408, 413, 414, 429, 431, 500, and 505. HTTP pipelining, chunked bodies, TLS, compression, and HTTP/2+ are intentionally outside this version.
