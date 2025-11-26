#ifndef CHAT_COMMON_DATABASE_MANAGER_H
#define CHAT_COMMON_DATABASE_MANAGER_H

#include <string>
#include <memory>
#include <mutex>
#include <queue>
#include <condition_variable>

#ifdef HAVE_MYSQL
#include <mysql/mysql.h>
#else
// MySQL不可用时使用占位符
typedef void MYSQL;
#endif

namespace chat {
namespace common {

class DatabaseManager {
public:
    DatabaseManager(const std::string& host, int port,
                   const std::string& database,
                   const std::string& user, const std::string& password);
    ~DatabaseManager();
    
    bool initialize();
    void close();
    
    // 连接池
    MYSQL* getConnection();
    void releaseConnection(MYSQL* conn);
    
    // 用户相关
    bool saveUser(const std::string& user_id, const std::string& username,
                 const std::string& password_hash, const std::string& salt);
    bool loadUser(const std::string& username, std::string& user_id,
                 std::string& password_hash, std::string& salt);
    bool userExists(const std::string& username);
    bool updateUserLastLogin(const std::string& username, int64_t login_time);
    
private:
    std::string host_;
    int port_;
    std::string database_;
    std::string user_;
    std::string password_;
    
    std::queue<MYSQL*> connection_pool_;
    std::mutex pool_mutex_;
    std::condition_variable pool_condition_;
    int pool_size_;
    
    MYSQL* createConnection();
    void closeConnection(MYSQL* conn);
    bool createTables();
};

} // namespace common
} // namespace chat

#endif // CHAT_COMMON_DATABASE_MANAGER_H

