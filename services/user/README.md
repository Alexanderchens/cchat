# User Service

用户服务，负责用户信息管理和在线状态管理。

## 功能

1. **GetUserInfo** - 获取用户信息（通过用户名或用户ID）
2. **UpdateUserInfo** - 更新用户信息
3. **GetOnlineUsers** - 获取在线用户列表
4. **UpdateUserStatus** - 更新用户在线状态

## 架构

- **数据库**: MySQL (用户信息存储)
- **缓存**: Redis (在线状态管理，使用Set存储在线用户列表)
- **通信**: gRPC

## 编译

```bash
cd build
cmake ..
make user_service
```

## 运行

```bash
./build/bin/user_service \
    --grpc-port 50055 \
    --db-host localhost \
    --db-port 3306 \
    --db-name chatdb \
    --db-user root \
    --db-password "" \
    --redis-host localhost \
    --redis-port 6379
```

## Redis数据结构

- **在线用户Set**: `users:online` - 存储所有在线用户的用户名

## 数据库表

使用 `users` 表，包含以下字段：
- user_id
- username
- is_online
- created_at
- last_login

## 注意事项

1. 在线状态优先从Redis读取，保证实时性
2. 更新状态时同时更新Redis和MySQL
3. 使用连接池管理数据库连接

