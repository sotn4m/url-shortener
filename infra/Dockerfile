FROM docker.io/library/gcc:14 AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    cmake \
    libboost-dev \
    libsqlite3-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DURL_SHORTENER_BUILD_TESTS=OFF \
    && cmake --build build -j"$(nproc)"

FROM docker.io/library/debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    libsqlite3-0 \
    ca-certificates \
    curl \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /src/build/url-shortener /usr/local/bin/url-shortener

EXPOSE 8080
VOLUME ["/data"]

ENTRYPOINT ["/usr/local/bin/url-shortener"]
