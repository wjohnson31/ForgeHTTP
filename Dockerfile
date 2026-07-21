# syntax=docker/dockerfile:1

FROM debian:bookworm-slim AS builder

RUN apt-get update \
  && apt-get install -y --no-install-recommends cmake g++ make \
  && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt .
COPY include include
COPY src src
COPY tests/unit tests/unit

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  && cmake --build build -j"$(nproc)" \
  && ctest --test-dir build --output-on-failure

FROM debian:bookworm-slim AS runtime

RUN apt-get update \
  && apt-get install -y --no-install-recommends ca-certificates curl \
  && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /src/build/forgehttp /usr/local/bin/forgehttp
COPY public /app/public

EXPOSE 8080

USER nobody:nogroup

ENTRYPOINT ["forgehttp"]
CMD ["--mode", "epoll", "--workers", "4", "--port", "8080", "--root", "/app/public", "--host", "0.0.0.0"]
