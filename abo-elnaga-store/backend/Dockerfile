# Build stage
FROM ubuntu:22.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive

# Install dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libpq-dev \
    libssl-dev \
    libjsoncpp-dev \
    uuid-dev \
    libhiredis-dev \
    libboost-all-dev \
    && rm -rf /var/lib/apt/lists/*

# Install Drogon
WORKDIR /tmp
RUN git clone --branch v1.9.3 --depth 1 https://github.com/drogonframework/drogon.git \
    && cd drogon \
    && mkdir build && cd build \
    && cmake .. -DCMAKE_BUILD_TYPE=Release \
    && make -j$(nproc) \
    && make install

# Install bcrypt
RUN git clone --depth 1 https://github.com/ryankurte/bcrypt.git \
    && cd bcrypt \
    && mkdir build && cd build \
    && cmake .. -DCMAKE_BUILD_TYPE=Release \
    && make -j$(nproc) \
    && make install

# Build application
WORKDIR /app
COPY CMakeLists.txt config.json ./
COPY src/ src/
COPY include/ include/

RUN mkdir build && cd build \
    && cmake .. -DCMAKE_BUILD_TYPE=Release \
    && make -j$(nproc)

# Runtime stage
FROM ubuntu:22.04 AS runtime

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    libpq5 \
    libssl3 \
    libjsoncpp25 \
    uuid-runtime \
    libhiredis0.14 \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY --from=builder /app/build/abo_elnaga_backend ./abo_elnaga_backend
COPY --from=builder /app/config.json ./config.json

# Create non-root user
RUN useradd -m -u 1000 appuser && chown -R appuser:appuser /app
USER appuser

EXPOSE 8080

HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD curl -f http://localhost:8080/health || exit 1

CMD ["./abo_elnaga_backend"]