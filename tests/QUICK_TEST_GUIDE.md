# 测试快速参考指南

本文档提供快速测试命令和常用测试场景。

## 🚀 快速开始

### 1. 启动所有服务
```bash
cd tests/scripts
./e2e_test.sh
```

### 2. 运行自动化测试
```bash
cd tests/scripts
./automated_test.sh
```

### 3. 交互式客户端测试
```bash
# 终端1: 启动第一个客户端
./tests/scripts/test_client_interactive.sh start-client1

# 终端2: 启动第二个客户端
./tests/scripts/test_client_interactive.sh start-client2
```

## 📋 测试脚本列表

| 脚本 | 功能 | 使用场景 |
|------|------|----------|
| `e2e_test.sh` | 端到端测试 | 启动所有服务并检查健康状态 |
| `automated_test.sh` | 自动化测试 | 运行自动化测试套件 |
| `test_client_interactive.sh` | 交互式客户端测试 | 便捷的客户端测试助手 |
| `integration_test.sh` | 集成测试 | 测试服务集成 |
| `test_client.sh` | 客户端连接测试 | 测试TCP连接 |
| `test_message_flow.sh` | 消息流程测试 | 测试消息发送接收 |

## 🧪 常用测试场景

### 场景1: 用户注册和登录

**终端1 (客户端1):**
```
/register alice password123
/login alice password123
```

**验证:**
- 注册成功消息
- 登录成功并收到token
- 客户端显示"Logged in as alice"

### 场景2: 私聊消息

**终端1 (alice):**
```
/msg bob Hello, Bob!
```

**终端2 (bob):**
```
/msg alice Hi, Alice!
```

**验证:**
- 消息成功发送
- 对方收到消息
- 消息显示正确的发送者和内容

### 场景3: 群组功能

**终端1 (alice):**
```
/group create developers
/group join 1
/group list
/group 1 Hello everyone!
```

**终端2 (bob):**
```
/group join 1
/group list
/group 1 Hi team!
```

**验证:**
- 群组创建成功
- 两个用户都能加入群组
- 群组消息被所有成员收到

### 场景4: 用户列表

**终端1 (alice):**
```
/users
```

**验证:**
- 显示在线用户列表
- 包含alice和bob

## 🔍 检查服务状态

```bash
# 检查所有服务
./tests/scripts/test_client_interactive.sh check-services

# 或使用集成测试
./tests/scripts/integration_test.sh
```

## 📊 测试结果

### 自动化测试输出示例

```
========================================
  Automated Test Suite
========================================

[INFO] Test 1: Service Health Check
[PASS] Gateway service is running
[PASS] All services are healthy

[INFO] Test 2: TCP Connection Test
[PASS] TCP connection to Gateway established

[INFO] Test 3: Client Startup Test
[PASS] Client can start and connect

========================================
  Test Results
========================================
Passed: 3
Failed: 0
Total:  3

All tests passed! ✓
```

## 🐛 故障排查

### 问题1: 服务启动失败

**检查:**
```bash
# 检查端口占用
lsof -i :8888
lsof -i :50052

# 检查日志
tail -f logs/gateway_service.log
tail -f logs/auth_service.log
```

### 问题2: 客户端连接失败

**检查:**
```bash
# 检查Gateway是否运行
nc -z localhost 8888

# 检查防火墙
# macOS: 系统偏好设置 > 安全性与隐私 > 防火墙
```

### 问题3: 消息发送失败

**检查:**
- 用户是否已登录（需要token）
- Message Service是否运行
- Redis连接是否正常

**查看日志:**
```bash
tail -f logs/message_service.log
tail -f logs/gateway_service.log
```

## 📝 测试检查清单

### 基础功能
- [ ] 用户注册
- [ ] 用户登录
- [ ] 私聊消息发送
- [ ] 私聊消息接收
- [ ] 群组创建
- [ ] 群组加入
- [ ] 群组消息发送
- [ ] 群组消息接收
- [ ] 用户列表查询
- [ ] 群组列表查询

### 错误处理
- [ ] 重复注册错误
- [ ] 错误密码登录失败
- [ ] 未登录发送消息失败
- [ ] 发送给不存在用户失败

### 性能
- [ ] 多个用户同时在线
- [ ] 大量消息发送
- [ ] 群组消息广播

## 🎯 测试最佳实践

1. **先启动服务**: 使用 `e2e_test.sh` 启动所有服务
2. **运行自动化测试**: 使用 `automated_test.sh` 验证基础功能
3. **手动测试**: 使用 `test_client_interactive.sh` 进行交互式测试
4. **检查日志**: 遇到问题时查看 `logs/` 目录下的日志文件
5. **清理测试数据**: 测试完成后清理测试用户和群组

## 📚 相关文档

- [端到端测试指南](./E2E_TEST_GUIDE.md) - 详细的端到端测试说明
- [测试文档](./README.md) - 完整的测试文档
- [客户端README](../../client/README.md) - 客户端使用说明

## 💡 提示

- 使用 `test_client_interactive.sh` 可以快速启动测试客户端
- 自动化测试需要 `expect` 和 `python3`（可选）
- 所有测试脚本都支持 `--help` 查看帮助信息
- 日志文件位于 `logs/` 目录

