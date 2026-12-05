FROM debian:trixie-slim AS builder

WORKDIR /src

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        ninja-build \
        pkg-config \
        nlohmann-json3-dev \
        libpqxx-dev \
        libssl-dev \
        libboost-dev \
    && rm -rf /var/lib/apt/lists/*

COPY cloudlet-protocol/ ./cloudlet-protocol/
COPY cloudlet-server/   ./cloudlet-server/

RUN printf '%s\n' \
        'cmake_minimum_required(VERSION 3.31.6)' \
        'project(Cloudlet LANGUAGES CXX)' \
        'add_subdirectory(cloudlet-protocol)' \
        'add_subdirectory(cloudlet-server)' \
        > CMakeLists.txt

RUN cmake -S . -B build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_TESTING=OFF

RUN cmake --build build --target cloudlet-server -j "$(nproc)"


FROM debian:trixie-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
        libpqxx-7.10 \
        libssl3t64 \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY --from=builder /src/build/cloudlet-server/cloudlet-server ./cloudlet-server

CMD ["./cloudlet-server"]
