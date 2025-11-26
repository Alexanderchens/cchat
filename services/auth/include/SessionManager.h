#ifndef CHAT_AUTH_SESSION_MANAGER_H
#define CHAT_AUTH_SESSION_MANAGER_H

#include <string>

namespace chat {
namespace common {
    class RedisClient;
}

namespace chat {
namespace auth {

class SessionManager {
public:
    SessionManager(chat::common::RedisClient* redis);
    
    bool createSession(const std::string& token, const std::string& username, 
                      int expire_seconds = 3600);
    bool validateSession(const std::string& token, std::string& username);
    bool deleteSession(const std::string& token);
    bool refreshSession(const std::string& token, int expire_seconds = 3600);
    
private:
    chat::common::RedisClient* redis_client_;
    std::string session_prefix_ = "session:";
};

} // namespace auth
} // namespace chat

#endif // CHAT_AUTH_SESSION_MANAGER_H

