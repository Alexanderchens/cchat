# 快速测试指南

## 快速开始

### 1. 编译测试

```bash
cd /Users/chenchao/code/cchat
mkdir -p build
cd build
cmake ..
make test_common test_auth test_message test_group
```

### 2. 运行单元测试

```bash
# 运行所有测试
cd build
./bin/test_common
./bin/test_auth
./bin/test_message
./bin/test_group

# 或使用ctest
ctest --output-on-failure
```

### 3. 设置测试环境（可选）

如果需要测试数据库和Redis连接：

```bash
# 启动基础设施
docker-compose up -d mysql redis consul

# 等待服务就绪
sleep 5

# 运行集成测试
./tests/scripts/integration_test.sh
```

## 测试输出示例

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

