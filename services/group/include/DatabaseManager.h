#ifndef CHAT_GROUP_DATABASE_MANAGER_H
#define CHAT_GROUP_DATABASE_MANAGER_H

#include <string>
#include <vector>
#include <memory>
#include <queue>
#include <mutex>
#include <condition_variable>

// 前向声明 MySQL 结构体（在命名空间外，避免命名空间污染）
struct MYSQL;

struct GroupInfoData {
    std::string group_id;
    std::string group_name;
    std::string creator;
    std::string description;
    int64_t created_at;
    int max_members;
};

struct GroupMemberData {
    std::string username;
    std::string role;
    int64_t joined_at;
};

struct UserGroupInfoData {
    std::string group_id;
    std::string group_name;
    int64_t joined_at;
};

namespace chat {
namespace group {

class DatabaseManager {
public:
    DatabaseManager(const std::string& host, int port,
                   const std::string& database,
                   const std::string& user, const std::string& password);
    ~DatabaseManager();
    
    bool initialize();
    void close();
    
    // 群组相关
    bool saveGroup(const std::string& group_id, const std::string& group_name,
                  const std::string& creator, const std::string& description,
                  int64_t created_at);
    
    std::shared_ptr<GroupInfoData> loadGroup(const std::string& group_id);
    bool deleteGroup(const std::string& group_id);
    
    // 成员相关
    bool addGroupMember(const std::string& group_id, const std::string& username,
                       const std::string& role, int64_t joined_at);
    bool removeGroupMember(const std::string& group_id, const std::string& username);
    bool isGroupMember(const std::string& group_id, const std::string& username);
    int getGroupMemberCount(const std::string& group_id);
    std::vector<GroupMemberData> loadGroupMembers(const std::string& group_id);
    std::vector<UserGroupInfoData> loadUserGroups(const std::string& username);
    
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

} // namespace group
} // namespace chat

#endif // CHAT_GROUP_DATABASE_MANAGER_H

