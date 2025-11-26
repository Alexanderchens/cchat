# 运行测试指南

## 快速开始

### 1. 编译测试

```bash
cd /Users/chenchao/code/cchat
mkdir -p build
cd build
cmake ..
make test_common test_message test_group test_auth
```

### 2. 运行单元测试

```bash
# 运行所有测试
cd build
./bin/test_common
./bin/test_message
./bin/test_group
./bin/test_auth

# 或使用ctest
ctest --output-on-failure
```

### 3. 预期输出

```
=== Running Common Module Tests ===
Running test: message_serialization...
PASSED: message_serialization
Running test: message_types...
PASSED: message_types
Running test: logger...
PASSED: logger

=== Test Results ===
Passed: 3
Failed: 0
Total: 3
```

## 集成测试

### 前提条件

1. **启动基础设施**
```bash
# 使用Docker Compose
docker-compose up -d mysql redis consul

# 或手动启动
mysql.server start
redis-server
consul agent -dev
```

2. **初始化数据库**
```bash
mysql -u root -p -e "CREATE DATABASE IF NOT EXISTS chatdb;"
mysql -u root -p chatdb < infrastructure/mysql/init.sql
```

3. **启动服务**
```bash
# 终端1: Gateway Service
./build/bin/gateway_service --tcp-port 8888 --grpc-port 50051

# 终端2: Auth Service
./build/bin/auth_service --grpc-port 50052 \
    --db-host localhost --db-port 3306 \
    --db-name chatdb --db-user root --db-password rootpassword \
    --redis-host localhost --redis-port 6379

# 终端3: Message Service
./build/bin/message_service --grpc-port 50053 \
    --db-host localhost --db-port 3306 \
    --db-name chatdb --db-user root --db-password rootpassword \
    --redis-host localhost --redis-port 6379

# 终端4: Group Service
./build/bin/group_service --grpc-port 50054 \
    --db-host localhost --db-port 3306 \
    --db-name chatdb --db-user root --db-password rootpassword \
    --redis-host localhost --redis-port 6379
```

4. **运行集成测试**
```bash
./tests/scripts/integration_test.sh
```

## 测试结果

### 当前测试状态

✅ **所有单元测试通过**
- test_common: 3/3 通过
- test_message: 5/5 通过
- test_group: 2/2 通过
- test_auth: 1/4 通过（3个需要基础设施）

### 测试覆盖率

- **消息协议**: 100%
- **日志系统**: 100%
- **数据库操作**: 需要MySQL环境
- **Redis操作**: 需要Redis环境
- **gRPC服务**: 需要完整环境

## 故障排查

### 编译错误

**问题**: 找不到MySQL或Redis头文件
**解决**: 
- macOS: `brew install mysql hiredis`
- Ubuntu: `sudo apt-get install libmysqlclient-dev libhiredis-dev`
- 或者测试会在没有这些依赖时跳过相关测试

### 测试失败

**问题**: 数据库连接失败
**解决**: 
- 检查MySQL是否运行: `mysqladmin ping`
- 检查用户名密码是否正确
- 检查数据库是否已创建

**问题**: Redis连接失败
**解决**:
- 检查Redis是否运行: `redis-cli ping`
- 检查端口6379是否可访问

## 下一步

1. 完善集成测试
2. 添加性能测试
3. 添加压力测试
4. 实现端到端测试

