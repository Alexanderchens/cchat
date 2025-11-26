FROM ubuntu:22.04

# 安装依赖
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    pkg-config \
    libgrpc++-dev \
    libprotobuf-dev \
    protobuf-compiler \
    libmysqlclient-dev \
    libhiredis-dev \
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
    make message_service -j$(nproc)

# 暴露端口
EXPOSE 50053

# 运行服务
CMD ["./build/bin/message_service", \
     "--grpc-port", "50053", \
     "--db-host", "${DB_HOST}", \
     "--db-port", "${DB_PORT}", \
     "--db-name", "${DB_NAME}", \
     "--db-user", "${DB_USER}", \
     "--db-password", "${DB_PASSWORD}", \
     "--redis-host", "${REDIS_HOST}", \
     "--redis-port", "${REDIS_PORT}"]

