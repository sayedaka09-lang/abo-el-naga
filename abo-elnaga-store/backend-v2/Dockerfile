# Ubuntu ships Drogon prebuilt, so nothing is compiled from GitHub.
FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    g++ cmake make libdrogon-dev libpq-dev libssl-dev libjsoncpp-dev uuid-dev zlib1g-dev \
    libbrotli-dev libhiredis-dev libsqlite3-dev libmariadb-dev libmariadb-dev-compat libyaml-cpp-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY CMakeLists.txt ./
COPY src src
RUN cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2
RUN useradd -m appuser
USER appuser
CMD ["./build/api"]
