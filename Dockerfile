# Multi-stage image that builds the project and keeps only the server runtime bits.
FROM ubuntu:24.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       build-essential \
       cmake \
       git \
       curl \
       ninja-build \
       ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . /app

# Build only the server target in release mode inside an isolated tree.
RUN cmake -S . -B build-arm64 -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build-arm64 --target Server --config Release

FROM ubuntu:24.04 AS runtime

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       ca-certificates \
       libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/race-condition

COPY --from=builder /app/build-arm64/Server /usr/local/bin/race-condition-server

EXPOSE 12345

# Default to binding on all interfaces and the sample port; override at runtime.
ENTRYPOINT ["/usr/local/bin/race-condition-server"]
CMD ["0.0.0.0", "12345"]
