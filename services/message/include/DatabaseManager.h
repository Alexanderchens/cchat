#ifndef CHAT_MESSAGE_DATABASE_MANAGER_H
#define CHAT_MESSAGE_DATABASE_MANAGER_H

#include <string>
#include <vector>
#include "Message.h"

namespace chat {
namespace message {

class DatabaseManager {
public:
    DatabaseManager(const std::string& host, int port,
                   const std::string& database,
                   const std::string& user, const std::string& password);
    ~DatabaseManager();
    
    bool initialize();
    void close();
    
    // 消息相关
    bool saveMessage(const std::string& message_id, int message_type,
                    const std::string& from_user, const std::string& to_user,
                    const std::string& group_id, const std::string& content,
                    int64_t timestamp);
    
    std::vector<chat::common::Message> loadMessageHistory(const std::string& from_user,
                                                          const std::string& to_user,
                                                          int limit = 100);
    
    std::vector<chat::common::Message> loadGroupMessageHistory(const std::string& group_id,
                                                               int limit = 100);
    
private:
    std::string host_;
    int port_;
    std::string database_;
    std::string user_;
    std::string password_;
    
    struct MYSQL* getConnection();
    void releaseConnection(struct MYSQL* conn);
    
    std::queue<struct MYSQL*> connection_pool_;
    std::mutex pool_mutex_;
    std::condition_variable pool_condition_;
    int pool_size_;
    
    struct MYSQL* createConnection();
    void closeConnection(struct MYSQL* conn);
};

} // namespace message
} // namespace chat

#endif // CHAT_MESSAGE_DATABASE_MANAGER_H

