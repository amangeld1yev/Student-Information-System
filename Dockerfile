# syntax=docker/dockerfile:1

# ---------------------------------------------------------------------------
# Build stage: compile the CLI against libpqxx.
# ---------------------------------------------------------------------------
FROM ubuntu:24.04 AS builder

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get -o Acquire::Retries=5 -o Acquire::http::Timeout=30 update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        pkg-config \
        libpqxx-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src

COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src

RUN cmake -S . -B build \
        -DCMAKE_BUILD_TYPE=Release \
        -DSIS_BUILD_TESTS=OFF \
    && cmake --build build --parallel "$(nproc)" \
    && cmake --install build --prefix /opt/sis

# ---------------------------------------------------------------------------
# Runtime stage: only the binary and its shared-library dependencies.
# ---------------------------------------------------------------------------
FROM ubuntu:24.04 AS runtime

ARG DEBIAN_FRONTEND=noninteractive

LABEL org.opencontainers.image.title="SIS - Student Information System CLI" \
      org.opencontainers.image.description="C++17 CLI backed by PostgreSQL (libpqxx)" \
      org.opencontainers.image.version="1.0.0" \
      org.opencontainers.image.licenses="MIT"

RUN apt-get -o Acquire::Retries=5 -o Acquire::http::Timeout=30 update \
    && apt-get install -y --no-install-recommends \
        libpq5 \
        libpqxx-7.8t64 \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/* \
    && groupadd --system sis \
    && useradd --system --gid sis --create-home --home-dir /home/sis sis \
    && mkdir -p /var/log/sis \
    && chown -R sis:sis /var/log/sis

COPY --from=builder /opt/sis/bin/sis /usr/local/bin/sis
COPY sql/schema.sql /usr/local/share/sis/schema.sql

ENV SIS_LOG_LEVEL=info

USER sis
WORKDIR /home/sis

ENTRYPOINT ["/usr/local/bin/sis"]
CMD ["help"]
