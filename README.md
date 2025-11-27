# cchat - 微服务聊天系统

基于C++17的微服务架构实时聊天系统，支持文字实时聊天、注册登录、群组聊天等功能。

## 项目结构

```
cchat/
├── client/                 # 客户端代码
├── common/                 # 公共模块
│   ├── proto/             # Protocol Buffers定义
│   ├── include/           # 头文件
│   └── src/               # 源文件
├── services/              # 微服务
│   ├── gateway/          # Gateway Service (网关服务)
│   ├── auth/             # Auth Service (认证服务)
│   ├── message/          # Message Service (消息服务)
│   ├── group/            # Group Service (群组服务)
│   ├── user/             # User Service (用户服务)
│   └── notification/     # Notification Service (通知服务)
├── docs/                  # 设计文档
└── CMakeLists.txt         # 根CMake文件
```

## 技术栈

- **语言**: C++17
- **构建系统**: CMake
- **服务通信**: gRPC
- **数据库**: MySQL
- **缓存**: Redis
- **服务发现**: Consul
- **API网关**: Nginx

## 依赖安装

### Ubuntu/Debian

```bash
# 安装基础依赖
sudo apt-get update
sudo apt-get install -y build-essential cmake pkg-config

# 安装gRPC和Protocol Buffers
sudo apt-get install -y libgrpc++-dev libprotobuf-dev protobuf-compiler

# 安装MySQL客户端
sudo apt-get install -y libmysqlclient-dev

# 安装Redis客户端 (hiredis)
sudo apt-get install -y libhiredis-dev

# 安装OpenSSL (用于密码哈希)
sudo apt-get install -y libssl-dev

# 安装libcurl (用于Consul客户端)
sudo apt-get install -y libcurl4-openssl-dev
```

### macOS

```bash
# 使用Homebrew安装
brew install cmake grpc protobuf mysql openssl
brew install hiredis curl
```

## 编译

```bash
# 创建构建目录
mkdir build
cd build

# 配置CMake
cmake ..

# 编译
make -j$(nproc)

# 编译特定服务
make gateway_service
make auth_service
```

## 运行

### 1. 启动基础设施

首先需要启动MySQL、Redis和Consul：

```bash
# 使用Docker Compose (推荐)
docker-compose up -d mysql redis consul

# 或手动启动
# MySQL: 确保MySQL服务运行在localhost:3306
# Redis: redis-server
# Consul: consul agent -dev
```

### 2. 初始化数据库

```bash
# 创建数据库
mysql -u root -p -e "CREATE DATABASE IF NOT EXISTS chatdb;"

# 数据库表会在服务启动时自动创建
```

### 3. 启动服务

#### Gateway Service

```bash
./build/bin/gateway_service --tcp-port 8888 --grpc-port 50051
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

#### Message Service

```bash
./build/bin/message_service \
    --grpc-port 50053 \
    --db-host localhost \
    --db-port 3306 \
    --db-name chatdb \
    --db-user root \
    --db-password your_password \
    --redis-host localhost \
    --redis-port 6379
```

#### Group Service

```bash
./build/bin/group_service \
    --grpc-port 50054 \
    --db-host localhost \
    --db-port 3306 \
    --db-name chatdb \
    --db-user root \
    --db-password your_password \
    --redis-host localhost \
    --redis-port 6379
```

## 开发进度

### 已完成 ✅
- [x] 项目结构搭建
- [x] CMake构建系统
- [x] Protocol Buffers接口定义（auth, message, group, user, notification）
- [x] 公共模块 (Message, Logger, DatabaseManager, RedisClient)
- [x] Gateway Service（TCP监听、连接管理、消息路由）
- [x] Auth Service（注册、登录、登出、Token验证）
- [x] Message Service（消息存储、历史查询、消息队列）
- [x] Group Service（群组创建、成员管理、群组查询）
- [x] User Service（用户信息管理、在线状态管理）
- [x] Notification Service（通知发送、推送、历史查询）
- [x] Docker Compose配置
- [x] Nginx负载均衡配置
- [x] MySQL数据库初始化脚本
- [x] 单元测试框架和测试用例
- [x] 集成测试脚本

### 进行中 🚧
- [ ] Consul服务注册和发现完善

### 待实现 📋
- [ ] User Service（用户信息管理）
- [ ] Notification Service（通知服务）
- [ ] 客户端实现
- [ ] 单元测试
- [ ] 集成测试

## 文档

详细设计文档请参考 `docs/` 目录：

- [总体架构设计](docs/01-总体架构设计.md)
- [服务器端模块设计](docs/02-服务器端模块设计.md)
- [客户端模块设计](docs/03-客户端模块设计.md)
- [通信协议设计](docs/04-通信协议设计.md)
- [数据库设计](docs/05-数据库设计.md)
- [开发计划](docs/06-开发计划.md)
- [微服务架构设计](docs/07-微服务架构设计.md)
- [Nginx配置指南](docs/08-Nginx配置指南.md)

## 许可证

MIT License

