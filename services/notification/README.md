# Notification Service

通知服务，负责系统通知的发送、推送和管理。

## 功能

1. **SendNotification** - 发送通知到指定用户
2. **SubscribeNotifications** - 订阅通知（流式推送）
3. **GetNotificationHistory** - 获取通知历史记录
4. **MarkNotificationRead** - 标记通知为已读

## 架构

- **存储**: Redis (通知队列和历史记录)
- **通信**: gRPC (支持流式推送)

## Redis数据结构

- **通知队列**: `notifications:queue:{username}` - List，存储待推送的通知
- **通知历史**: `notifications:history:{username}` - List，存储通知ID列表
- **通知详情**: `notification:{notification_id}` - String，存储通知的JSON数据（24小时过期）

## 通知类型

- SYSTEM - 系统通知
- MESSAGE - 消息通知
- GROUP_INVITE - 群组邀请
- GROUP_MESSAGE - 群组消息通知
- USER_STATUS - 用户状态通知

## 编译

```bash
cd build
cmake ..
make notification_service
```

## 运行

```bash
./build/bin/notification_service \
    --grpc-port 50056 \
    --redis-host localhost \
    --redis-port 6379
```

## 使用示例

### 发送通知
```cpp
SendNotificationRequest request;
request.set_target_user("alice");
request.set_type(NotificationType::MESSAGE);
request.set_title("新消息");
request.set_content("您有一条新消息");
request.set_timestamp(time(nullptr));
```

### 订阅通知（流式）
```cpp
SubscribeNotificationsRequest request;
request.set_username("alice");
auto stream = stub_->SubscribeNotifications(&context, request);
SubscribeNotificationsResponse response;
while (stream->Read(&response)) {
    // 处理通知
}
```

## 注意事项

1. 通知队列使用List结构，支持FIFO顺序
2. 通知详情默认24小时过期
3. 流式订阅会持续监听队列，直到客户端断开
4. 通知历史使用List存储，支持分页查询

