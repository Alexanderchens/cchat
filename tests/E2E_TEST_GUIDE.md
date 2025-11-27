# 端到端测试指南

本文档介绍如何运行端到端测试，验证完整的消息发送和接收流程。

## 前置条件

1. **构建项目**
   ```bash
   cd /path/to/cchat
   mkdir -p build && cd build
   cmake ..
   make -j4
   ```

2. **启动依赖服务**
   - Redis: `redis-server` (默认端口 6379)
   - MySQL: `mysql.server start` (默认端口 3306)
   - Consul (可选): `consul agent -dev` (默认端口 8500)

3. **初始化数据库**
   ```bash
   mysql -u root -p < infrastructure/mysql/init.sql
   ```

## 运行端到端测试

### 方法1: 使用自动化测试脚本

```bash
cd tests/scripts
./e2e_test.sh
```

这个脚本会：
1. 检查依赖服务（Redis、MySQL）
2. 按顺序启动所有微服务
3. 检查服务健康状态
4. 验证TCP连接
5. 检查服务日志
6. 保持服务运行，等待手动测试

### 方法2: 手动测试完整流程

#### 步骤1: 启动所有服务

```bash
# Terminal 1: Gateway Service
cd build/bin
./gateway_service --tcp-port 8888 --grpc-port 50051

# Terminal 2: Auth Service
./auth_service --grpc-port 50052

# Terminal 3: Message Service
./message_service --grpc-port 50053

# Terminal 4: Group Service
./group_service --grpc-port 50054

# Terminal 5: User Service
./user_service --grpc-port 50055

# Terminal 6: Notification Service
./notification_service --grpc-port 50056
```

或者使用启动脚本：
```bash
cd tests/scripts
./start_services.sh
```

#### 步骤2: 测试用户注册和登录

**Terminal A (用户1):**
```bash
cd build/bin
./chat_client --server localhost --port 8888
```

在客户端中执行：
```
/register alice password123
/login alice password123
```

**Terminal B (用户2):**
```bash
cd build/bin
./chat_client --server localhost --port 8888
```

在客户端中执行：
```
/register bob password123
/login bob password123
```

#### 步骤3: 测试私聊消息

**Terminal A (alice):**
```
/msg bob Hello, Bob!
```

**Terminal B (bob):**
应该能看到来自alice的消息。

**Terminal B (bob):**
```
/msg alice Hi, Alice! How are you?
```

**Terminal A (alice):**
应该能看到来自bob的回复。

#### 步骤4: 测试群组功能

**Terminal A (alice):**
```
/group create developers
/group join 1
/group list
```

**Terminal B (bob):**
```
/group join 1
/group list
```

**Terminal A (alice):**
```
/group 1 Hello everyone!
```

**Terminal B (bob):**
应该能看到群组消息。

#### 步骤5: 测试用户列表

**Terminal A (alice):**
```
/users
```

应该能看到在线用户列表（包括alice和bob）。

## 测试检查清单

### 基础功能测试
- [ ] 用户注册成功
- [ ] 用户登录成功
- [ ] 登录后收到token
- [ ] 私聊消息发送成功
- [ ] 私聊消息接收成功
- [ ] 群组创建成功
- [ ] 群组加入成功
- [ ] 群组消息发送成功
- [ ] 群组消息接收成功
- [ ] 用户列表查询成功
- [ ] 群组列表查询成功

### 错误处理测试
- [ ] 重复注册返回错误
- [ ] 错误密码登录失败
- [ ] 未登录发送消息失败
- [ ] 发送给不存在的用户失败
- [ ] 加入不存在的群组失败

### 性能测试
- [ ] 多个用户同时在线
- [ ] 大量消息发送
- [ ] 群组消息广播

## 日志检查

所有服务的日志文件位于 `logs/` 目录：
- `gateway_service.log`
- `auth_service.log`
- `message_service.log`
- `group_service.log`
- `user_service.log`
- `notification_service.log`
- `client.log`

检查日志中的错误：
```bash
grep -i "error\|fatal\|exception" logs/*.log
```

## 故障排查

### 问题1: 服务启动失败

**检查:**
- Redis是否运行: `redis-cli ping`
- MySQL是否运行: `mysql -u root -p -e "SELECT 1"`
- 端口是否被占用: `lsof -i :8888`

### 问题2: 客户端连接失败

**检查:**
- Gateway服务是否运行: `nc -z localhost 8888`
- 防火墙设置
- 服务日志中的错误信息

### 问题3: 消息发送失败

**检查:**
- 用户是否已登录（需要token）
- Message Service是否运行
- Redis连接是否正常
- 数据库连接是否正常

### 问题4: 消息接收失败

**检查:**
- Gateway Service的Redis订阅是否正常
- 目标用户是否在线
- 消息格式是否正确

## 自动化测试

未来可以添加自动化测试，使用以下方法：
1. 使用expect脚本自动化客户端交互
2. 使用Python脚本通过TCP socket发送消息
3. 使用gRPC客户端直接调用服务接口

## 参考

- [测试脚本说明](./scripts/README.md)
- [客户端使用指南](../../client/README.md)
- [服务启动指南](./RUN_TESTS.md)

