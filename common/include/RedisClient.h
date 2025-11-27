#ifndef CHAT_COMMON_REDIS_CLIENT_H
#define CHAT_COMMON_REDIS_CLIENT_H

#include <string>

struct redisContext;

namespace chat {
namespace common {

class RedisClient {
public:
    RedisClient(const std::string& host, int port);
    ~RedisClient();
    
    bool connect();
    void disconnect();
    
    bool set(const std::string& key, const std::string& value, int expire_seconds = 0);
    std::string get(const std::string& key);
    bool del(const std::string& key);
    bool exists(const std::string& key);
    
    // 订阅相关方法（需要单独的连接）
    bool subscribe(const std::string& channel);
    bool unsubscribe(const std::string& channel);
    bool getMessage(std::string& channel, std::string& message, int timeout_ms = 1000);
    
private:
    std::string host_;
    int port_;
    redisContext* context_;
    redisContext* subscribe_context_;  // 用于订阅的单独连接
};

} // namespace common
} // namespace chat

#endif // CHAT_COMMON_REDIS_CLIENT_H

