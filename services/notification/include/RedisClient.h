#ifndef CHAT_NOTIFICATION_REDIS_CLIENT_H
#define CHAT_NOTIFICATION_REDIS_CLIENT_H

#include <string>
#include <vector>

namespace chat {
namespace notification {

class RedisClient {
public:
    RedisClient(const std::string& host, int port);
    ~RedisClient();
    
    bool connect();
    void disconnect();
    
    // 通知队列操作
    bool pushNotification(const std::string& queue_key, const std::string& notification_data);
    std::vector<std::string> popNotifications(const std::string& queue_key, int count = 10);
    int getQueueLength(const std::string& queue_key);
    
    // 通知存储
    bool saveNotification(const std::string& key, const std::string& notification_data, int expire_seconds = 86400);
    std::string getNotification(const std::string& key);
    bool deleteNotification(const std::string& key);
    
    // 列表操作
    bool addToList(const std::string& list_key, const std::string& value);
    std::vector<std::string> getList(const std::string& list_key, int start = 0, int end = -1);
    bool removeFromList(const std::string& list_key, const std::string& value);
    int getListLength(const std::string& list_key);
    
private:
    std::string host_;
    int port_;
    void* context_; // redisContext*
};

} // namespace notification
} // namespace chat

#endif // CHAT_NOTIFICATION_REDIS_CLIENT_H

