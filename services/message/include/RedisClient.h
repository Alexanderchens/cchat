#ifndef CHAT_MESSAGE_REDIS_CLIENT_H
#define CHAT_MESSAGE_REDIS_CLIENT_H

#include <string>

struct redisContext;

namespace chat {
namespace message {

class RedisClient {
public:
    RedisClient(const std::string& host, int port);
    ~RedisClient();
    
    bool connect();
    void disconnect();
    
    bool lpush(const std::string& key, const std::string& value);
    std::string rpop(const std::string& key);
    bool publish(const std::string& channel, const std::string& message);
    bool exists(const std::string& key);
    
private:
    std::string host_;
    int port_;
    redisContext* context_;
};

} // namespace message
} // namespace chat

#endif // CHAT_MESSAGE_REDIS_CLIENT_H

