# 测试文档

## 测试概述

本项目包含单元测试和集成测试，用于验证各个服务的功能正确性。

## 测试结构

```
tests/
├── test_common.cpp      # 公共模块测试
├── test_auth.cpp        # Auth Service测试
├── test_message.cpp     # Message Service测试
├── test_group.cpp       # Group Service测试
└── scripts/
    ├── integration_test.sh    # 集成测试脚本
    ├── test_client.sh         # 客户端连接测试
    └── setup_test_env.sh      # 测试环境设置
```

## 运行测试

### 1. 单元测试

#### 编译测试
```bash
cd build
cmake ..
make test_common test_auth test_message test_group
```

#### 运行所有单元测试
```bash
cd build
ctest
```

#### 运行特定测试
```bash
./build/bin/test_common
./build/bin/test_auth
./build/bin/test_message
./build/bin/test_group
```

### 2. 集成测试

#### 设置测试环境
```bash
# 启动基础设施（MySQL, Redis, Consul）
./tests/scripts/setup_test_env.sh

# 或使用docker-compose
docker-compose up -d mysql redis consul
```

#### 启动服务
```bash
# 终端1: Gateway Service
./build/bin/gateway_service --tcp-port 8888 --grpc-port 50051

# 终端2: Auth Service
./build/bin/auth_service --grpc-port 50052 --db-host localhost --db-port 3306 \
    --db-name chatdb --db-user root --db-password rootpassword \
    --redis-host localhost --redis-port 6379

# 终端3: Message Service
./build/bin/message_service --grpc-port 50053 --db-host localhost --db-port 3306 \
    --db-name chatdb --db-user root --db-password rootpassword \
    --redis-host localhost --redis-port 6379

# 终端4: Group Service
./build/bin/group_service --grpc-port 50054 --db-host localhost --db-port 3306 \
    --db-name chatdb --db-user root --db-password rootpassword \
    --redis-host localhost --redis-port 6379
```

#### 运行集成测试
```bash
./tests/scripts/integration_test.sh
```

### 3. 客户端连接测试

```bash
./tests/scripts/test_client.sh
```

### 4. 自动化测试

运行自动化测试套件：
```bash
./tests/scripts/automated_test.sh
```

这个脚本会：
- 检查服务健康状态
- 测试TCP连接
- 测试客户端启动
- 使用expect自动化客户端交互（如果可用）
- 检查服务日志

### 5. 交互式客户端测试

便捷的客户端测试助手：
```bash
# 检查服务状态
./tests/scripts/test_client_interactive.sh check-services

# 启动第一个测试客户端
./tests/scripts/test_client_interactive.sh start-client1

# 启动第二个测试客户端（在另一个终端）
./tests/scripts/test_client_interactive.sh start-client2

# 运行快速自动化测试
./tests/scripts/test_client_interactive.sh quick-test
```

## 测试用例

### 公共模块测试 (test_common.cpp)
- ✅ 消息序列化/反序列化
- ✅ 消息类型验证
- ✅ 日志功能

### Auth Service测试 (test_auth.cpp)
- ✅ 密码哈希
- ✅ 数据库连接
- ✅ Redis连接
- ✅ Session管理

### Message Service测试 (test_message.cpp)
- ✅ 私聊消息
- ✅ 群组消息
- ✅ 消息序列化往返
- ✅ 特殊字符处理
- ✅ 时间戳验证

### Group Service测试 (test_group.cpp)
- ✅ 群组ID生成
- ✅ 群组名称验证

## 集成测试场景

### 1. 用户注册和登录流程
```
1. 客户端连接到Gateway Service
2. 发送注册请求
3. 验证注册成功
4. 发送登录请求
5. 验证登录成功并收到Token
```

### 2. 私聊消息流程
```
1. 用户A登录
2. 用户B登录
3. 用户A发送私聊消息给用户B
4. 验证消息存储到数据库
5. 验证用户B收到消息
```

### 3. 群组消息流程
```
1. 创建群组
2. 用户A加入群组
3. 用户B加入群组
4. 用户A发送群组消息
5. 验证用户A和用户B都收到消息
```

## 测试覆盖率

当前测试覆盖：
- ✅ 消息协议序列化
- ✅ 数据库操作
- ✅ Redis操作
- ✅ Session管理
- ⚠️ gRPC服务接口（需要手动测试）
- ⚠️ 端到端流程（需要客户端实现）

## 持续集成

### GitHub Actions示例
```yaml
name: Tests

on: [push, pull_request]

jobs:
  test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v2
      - name: Install dependencies
        run: |
          sudo apt-get update
          sudo apt-get install -y build-essential cmake libgrpc++-dev ...
      - name: Build
        run: |
          mkdir build && cd build
          cmake ..
          make
      - name: Run tests
        run: |
          cd build
          ctest --output-on-failure
```

## 调试测试

### 使用GDB调试测试
```bash
gdb ./build/bin/test_auth
(gdb) run
```

### 查看详细输出
```bash
# 设置日志级别为DEBUG
export LOG_LEVEL=DEBUG
./build/bin/test_auth
```

### 测试特定功能
```bash
# 只测试数据库连接
./build/bin/test_auth 2>&1 | grep database
```

## 故障排查

### 测试失败常见原因

1. **数据库连接失败**
   - 检查MySQL是否运行
   - 验证用户名密码
   - 确认数据库已创建

2. **Redis连接失败**
   - 检查Redis是否运行
   - 验证端口6379是否可访问

3. **服务未启动**
   - 检查服务是否在运行
   - 验证端口是否被占用

4. **编译错误**
   - 检查依赖是否安装
   - 验证CMake配置

## 添加新测试

### 添加单元测试
1. 在`tests/`目录创建新的测试文件
2. 在`tests/CMakeLists.txt`中添加可执行文件
3. 实现测试函数
4. 运行测试验证

### 添加集成测试
1. 在`tests/scripts/`目录创建测试脚本
2. 实现测试逻辑
3. 添加到`integration_test.sh`或创建独立脚本

## 性能测试

### 消息吞吐量测试
```bash
# TODO: 实现性能测试脚本
# 测试每秒消息处理量
# 测试并发连接数
# 测试延迟
```

## 测试最佳实践

1. **隔离性**: 每个测试应该独立，不依赖其他测试
2. **可重复性**: 测试应该可以重复运行并得到相同结果
3. **快速执行**: 单元测试应该快速执行
4. **清晰命名**: 测试函数名应该清晰描述测试内容
5. **错误信息**: 失败时应该提供清晰的错误信息

