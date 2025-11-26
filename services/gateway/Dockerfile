FROM ubuntu:22.04

# 安装依赖
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    pkg-config \
    libgrpc++-dev \
    libprotobuf-dev \
    protobuf-compiler \
    libssl-dev \
    libcurl4-openssl-dev \
    && rm -rf /var/lib/apt/lists/*

# 设置工作目录
WORKDIR /app

# 复制源代码
COPY . .

# 创建构建目录并编译
RUN mkdir -p build && cd build && \
    cmake .. && \
    make gateway_service -j$(nproc)

# 暴露端口
EXPOSE 8888 50051

# 运行服务
CMD ["./build/bin/gateway_service", "--tcp-port", "8888", "--grpc-port", "50051"]

