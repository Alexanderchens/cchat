# 测试脚本说明

本文档说明各个测试脚本的用途和使用方法。

## 脚本列表

### 1. e2e_test.sh - 端到端测试
**功能**: 启动所有服务并进行健康检查

**使用方法**:
```bash
# 使用默认配置（空密码）
./tests/scripts/e2e_test.sh

# 使用自定义MySQL密码
export DB_PASSWORD=your_password
./tests/scripts/e2e_test.sh
```

**说明**:
- 自动检查依赖服务（Redis、MySQL）
- 按顺序启动所有微服务
- 检查服务健康状态
- 保持服务运行，等待手动测试

### 2. automated_test.sh - 自动化测试
**功能**: 运行自动化测试套件

**使用方法**:
```bash
./tests/scripts/automated_test.sh
```

**测试内容**:
- 服务健康检查
- TCP连接测试
- 客户端启动测试
- 自动化客户端交互（需要expect）
- 消息协议测试（需要python3）
- 服务日志检查

### 3. test_client_interactive.sh - 交互式客户端测试
**功能**: 便捷的客户端测试助手

**使用方法**:
```bash
# 检查服务状态
./tests/scripts/test_client_interactive.sh check-services

# 启动第一个测试客户端
./tests/scripts/test_client_interactive.sh start-client1

# 启动第二个测试客户端
./tests/scripts/test_client_interactive.sh start-client2

# 运行快速自动化测试
./tests/scripts/test_client_interactive.sh quick-test
```

### 4. check_mysql.sh - MySQL密码检查
**功能**: 帮助找到正确的MySQL密码

**使用方法**:
```bash
./tests/scripts/check_mysql.sh
```

**说明**:
- 自动尝试常见密码
- 找到密码后显示设置方法

### 5. integration_test.sh - 集成测试
**功能**: 测试服务集成

**使用方法**:
```bash
./tests/scripts/integration_test.sh
```

### 6. test_client.sh - 客户端连接测试
**功能**: 测试TCP连接

**使用方法**:
```bash
./tests/scripts/test_client.sh
```

### 7. test_message_flow.sh - 消息流程测试
**功能**: 测试消息发送接收流程

**使用方法**:
```bash
./tests/scripts/test_message_flow.sh
```

### 8. start_services.sh - 启动基础设施
**功能**: 启动MySQL和Redis

**使用方法**:
```bash
./tests/scripts/start_services.sh
```

### 9. check_services.sh - 检查服务状态
**功能**: 检查所有服务状态

**使用方法**:
```bash
./tests/scripts/check_services.sh
```

### 10. test_db_connection.sh - 数据库连接测试
**功能**: 测试数据库连接

**使用方法**:
```bash
./tests/scripts/test_db_connection.sh
```

## 常见问题

### Q: Auth Service启动失败，提示MySQL密码错误
**A**: 
1. 运行 `./tests/scripts/check_mysql.sh` 找到正确的密码
2. 设置环境变量: `export DB_PASSWORD=your_password`
3. 重新运行测试脚本

### Q: 如何设置MySQL密码？
**A**: 
```bash
# 方法1: 设置环境变量
export DB_PASSWORD=your_password

# 方法2: 修改脚本中的默认值
# 编辑 e2e_test.sh，修改 DB_PASSWORD 变量
```

### Q: 服务启动后如何停止？
**A**: 
```bash
# 方法1: 使用Ctrl+C（如果在终端中运行）
# 方法2: 使用pkill
pkill -f gateway_service
pkill -f auth_service
# ... 其他服务

# 方法3: 使用e2e_test.sh的清理功能
# 脚本会在退出时自动清理
```

## 环境变量

| 变量名 | 说明 | 默认值 |
|--------|------|--------|
| DB_PASSWORD | MySQL密码 | "" (空) |
| DB_USER | MySQL用户 | root |
| DB_NAME | 数据库名 | chatdb |
| GATEWAY_HOST | Gateway主机 | localhost |
| GATEWAY_PORT | Gateway端口 | 8888 |

## 快速开始

1. **检查MySQL密码**:
   ```bash
   ./tests/scripts/check_mysql.sh
   ```

2. **设置密码（如果需要）**:
   ```bash
   export DB_PASSWORD=your_password
   ```

3. **启动所有服务**:
   ```bash
   ./tests/scripts/e2e_test.sh
   ```

4. **运行自动化测试**:
   ```bash
   # 在另一个终端
   ./tests/scripts/automated_test.sh
   ```

5. **测试客户端**:
   ```bash
   # 终端1
   ./tests/scripts/test_client_interactive.sh start-client1
   
   # 终端2
   ./tests/scripts/test_client_interactive.sh start-client2
   ```

