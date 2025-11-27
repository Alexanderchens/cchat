#include "SessionManager.h"
#include "../../common/include/RedisClient.h"

namespace chat {
namespace auth {

SessionManager::SessionManager(chat::common::RedisClient* redis)
    : redis_client_(redis) {
}

bool SessionManager::createSession(const std::string& token, const std::string& username,
                                  int expire_seconds) {
    std::string key = session_prefix_ + token;
    return redis_client_->set(key, username, expire_seconds);
}

bool SessionManager::validateSession(const std::string& token, std::string& username) {
    std::string key = session_prefix_ + token;
    username = redis_client_->get(key);
    return !username.empty();
}

bool SessionManager::deleteSession(const std::string& token) {
    std::string key = session_prefix_ + token;
    return redis_client_->del(key);
}

bool SessionManager::refreshSession(const std::string& token, int expire_seconds) {
    std::string username;
    if (!validateSession(token, username)) {
        return false;
    }
    return createSession(token, username, expire_seconds);
}

} // namespace auth
} // namespace chat

