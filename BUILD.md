# 构建和运行指南

## 前置要求

### 系统依赖

- CMake 3.15+
- C++17编译器 (GCC 7+, Clang 5+)
- MySQL 8.0+
- Redis 6+
- Consul 1.16+
- Docker & Docker Compose (可选)

### 库依赖

- gRPC
- Protocol Buffers
- MySQL Client Library
- Redis Client Library (hiredis)
- OpenSSL
- libcurl

## 本地构建

### 1. 安装依赖

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    pkg-config \
    libgrpc++-dev \
    libprotobuf-dev \
    protobuf-compiler \
    libmysqlclient-dev \
    libhiredis-dev \
    libssl-dev \
    libcurl4-openssl-dev
```

#### macOS
```bash
brew install cmake grpc protobuf mysql openssl hiredis curl
```

### 2. 编译项目

```bash
# 创建构建目录
mkdir build
cd build

# 配置CMake
cmake ..

# 编译所有目标
make -j$(nproc)

# 或编译特定服务
make gateway_service
make auth_service
```

### 3. 启动基础设施

#### 使用Docker Compose (推荐)

```bash
# 启动MySQL, Redis, Consul
docker-compose up -d mysql redis consul

# 查看日志
docker-compose logs -f
```

#### 手动启动

```bash
# MySQL
mysql.server start
# 或
sudo systemctl start mysql

# Redis
redis-server

# Consul
consul agent -dev
```

### 4. 初始化数据库

```bash
# 创建数据库
mysql -u root -p -e "CREATE DATABASE IF NOT EXISTS chatdb;"

# 运行初始化脚本
mysql -u root -p chatdb < infrastructure/mysql/init.sql
```

### 5. 运行服务

#### Gateway Service

```bash
./build/bin/gateway_service \
    --tcp-port 8888 \
    --grpc-port 50051
```

#### Auth Service

```bash
./build/bin/auth_service \
    --grpc-port 50052 \
    --db-host localhost \
    --db-port 3306 \
    --db-name chatdb \
    --db-user root \
    --db-password your_password \
    --redis-host localhost \
    --redis-port 6379
```

## Docker构建和运行

### 1. 构建镜像

```bash
# 构建所有服务
docker-compose build

# 构建特定服务
docker build -t chat-gateway:latest -f services/gateway/Dockerfile .
docker build -t chat-auth:latest -f services/auth/Dockerfile .
```

### 2. 启动所有服务

```bash
# 启动所有服务（包括基础设施）
docker-compose up -d

# 查看日志
docker-compose logs -f gateway
docker-compose logs -f auth

# 查看服务状态
docker-compose ps
```

### 3. 停止服务

```bash
# 停止所有服务
docker-compose down

# 停止并删除数据卷
docker-compose down -v
```

## 测试连接

### 测试Gateway Service

```bash
# TCP连接测试
telnet localhost 8888

# 或使用nc
nc localhost 8888
```

### 测试Auth Service

```bash
# 使用grpcurl测试gRPC服务
grpcurl -plaintext localhost:50052 list
grpcurl -plaintext -d '{"username":"test","password":"test123"}' \
    localhost:50052 chat.auth.AuthService/Register
```

### 测试数据库

```bash
mysql -u root -p chatdb -e "SELECT * FROM users;"
```

### 测试Redis

```bash
redis-cli ping
redis-cli keys "*"
```

## 常见问题

### 1. 编译错误：找不到gRPC库

```bash
# 确保gRPC已正确安装
pkg-config --modversion grpc++

# 如果未安装，使用vcpkg或从源码编译
```

### 2. MySQL连接失败

- 检查MySQL服务是否运行
- 确认用户名密码正确
- 检查防火墙设置
- 确认数据库已创建

### 3. Redis连接失败

- 检查Redis服务是否运行：`redis-cli ping`
- 确认端口6379未被占用
- 检查Redis配置

### 4. Consul连接失败

- 检查Consul是否运行：`consul members`
- 确认端口8500可访问
- 检查Consul日志

### 5. 端口冲突

如果端口被占用，可以修改：
- Gateway Service: `--tcp-port` 和 `--grpc-port`
- Auth Service: `--grpc-port`
- docker-compose.yml中的端口映射

## 开发模式

### 启用调试日志

在代码中设置日志级别：
```cpp
chat::common::Logger::getInstance().setLogLevel(chat::common::LogLevel::DEBUG);
```

### 使用GDB调试

```bash
gdb ./build/bin/gateway_service
(gdb) run --tcp-port 8888 --grpc-port 50051
```

### 使用Valgrind检查内存泄漏

```bash
valgrind --leak-check=full ./build/bin/gateway_service --tcp-port 8888
```

## 性能优化

### 编译优化

```bash
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

### 数据库优化

- 调整MySQL连接池大小
- 添加数据库索引
- 使用读写分离

### Redis优化

- 配置Redis内存限制
- 使用Redis集群
- 启用持久化

## 下一步

- [ ] 实现Message Service
- [ ] 实现Group Service
- [ ] 实现User Service
- [ ] 实现客户端
- [ ] 添加单元测试
- [ ] 添加集成测试
- [ ] 性能测试和优化

