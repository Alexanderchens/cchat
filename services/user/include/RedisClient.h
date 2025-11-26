#ifndef CHAT_USER_REDIS_CLIENT_H
#define CHAT_USER_REDIS_CLIENT_H

#include <string>
#include <vector>

namespace chat {
namespace user {

class RedisClient {
public:
    RedisClient(const std::string& host, int port);
    ~RedisClient();
    
    bool connect();
    void disconnect();
    
    // 在线状态管理
    bool setUserOnline(const std::string& username);
    bool setUserOffline(const std::string& username);
    bool isUserOnline(const std::string& username);
    
    // 在线用户列表
    std::vector<std::string> getOnlineUsers(int limit = 100, int offset = 0);
    int getOnlineUserCount();
    
private:
    std::string host_;
    int port_;
    void* context_; // redisContext*
    
    std::string getOnlineUsersSetKey();
};

} // namespace user
} // namespace chat

#endif // CHAT_USER_REDIS_CLIENT_H

