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
    
private:
    std::string host_;
    int port_;
    redisContext* context_;
};

} // namespace common
} // namespace chat

#endif // CHAT_COMMON_REDIS_CLIENT_H

