#ifndef CHAT_USER_DATABASE_MANAGER_H
#define CHAT_USER_DATABASE_MANAGER_H

#include <string>
#include <memory>
#include <map>
#include <cstdint>
#include <queue>
#include <mutex>
#include <condition_variable>

#ifdef HAVE_MYSQL
#include <mysql/mysql.h>
#else
typedef void MYSQL;
#endif

struct UserInfoData {
    std::string user_id;
    std::string username;
    bool is_online;
    int64_t created_at;
    int64_t last_login;
};

namespace chat {
namespace user {

class DatabaseManager {
public:
    DatabaseManager(const std::string& host, int port,
                   const std::string& database,
                   const std::string& user, const std::string& password);
    ~DatabaseManager();
    
    bool initialize();
    void close();
    
    // 用户信息相关
    std::shared_ptr<UserInfoData> getUserInfo(const std::string& username);
    std::shared_ptr<UserInfoData> getUserInfoById(const std::string& user_id);
    bool updateUserInfo(const std::string& username, const std::map<std::string, std::string>& fields);
    bool updateUserStatus(const std::string& username, bool is_online);
    
private:
    std::string host_;
    int port_;
    std::string database_;
    std::string user_;
    std::string password_;
    
    MYSQL* getConnection();
    void releaseConnection(MYSQL* conn);
    
    std::queue<MYSQL*> connection_pool_;
    std::mutex pool_mutex_;
    std::condition_variable pool_condition_;
    int pool_size_;
    
    MYSQL* createConnection();
    void closeConnection(MYSQL* conn);
};

} // namespace user
} // namespace chat

#endif // CHAT_USER_DATABASE_MANAGER_H

