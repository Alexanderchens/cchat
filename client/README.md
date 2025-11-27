# Chat Client

命令行实时聊天客户端，支持私聊、群组聊天等功能。

## 功能

- ✅ TCP连接管理
- ✅ 用户注册和登录
- ✅ 私聊消息发送和接收
- ✅ 群组消息发送和接收
- ✅ 群组创建和管理
- ✅ 在线用户列表
- ✅ 命令行界面
- ✅ 命令解析和执行

## 编译

```bash
cd build
cmake ..
make chat_client
```

## 运行

```bash
./build/bin/chat_client --server localhost --port 8888
```

## 使用

### 登录

```
/login <username> <password>
```

### 发送私聊消息

```
/msg <username> <message>
或
/m <username> <message>
```

### 发送群组消息

```
/group <group_id> <message>
或
/g <group_id> <message>
```

### 创建群组

```
/create <group_name> [description]
```

### 加入群组

```
/join <group_id>
```

### 退出群组

```
/leave <group_id>
```

### 查看群组列表

```
/groups
```

### 查看在线用户

```
/users
或
/u
```

### 退出客户端

```
/quit
或
/exit
或
/q
```

### 帮助

```
/help
或
/h
或
/?
```

### 清屏

```
/clear
```

## 架构

### 核心组件

1. **ClientSocket** - TCP连接管理
2. **ProtocolHandler** - 协议处理和消息创建
3. **MessageReceiver** - 消息接收线程
4. **ChatUI** - 命令行界面
5. **CommandParser** - 命令解析
6. **CommandExecutor** - 命令执行
7. **ChatClient** - 主客户端类

### 消息流程

1. 用户输入命令或消息
2. CommandParser解析输入
3. CommandExecutor执行命令
4. ProtocolHandler创建消息
5. ClientSocket发送消息
6. MessageReceiver接收响应
7. ChatUI显示结果

## 注意事项

1. 需要先登录才能发送消息
2. 消息接收是异步的，使用独立线程
3. UI更新使用互斥锁保护
4. 支持非阻塞socket操作

