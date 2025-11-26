#ifndef CHAT_GROUP_DATABASE_MANAGER_H
#define CHAT_GROUP_DATABASE_MANAGER_H

#include <string>
#include <vector>
#include <memory>

struct GroupInfo {
    std::string group_id;
    std::string group_name;
    std::string creator;
    std::string description;
    int64_t created_at;
    int max_members;
};

struct GroupMember {
    std::string username;
    std::string role;
    int64_t joined_at;
};

struct UserGroupInfo {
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
    
    std::shared_ptr<GroupInfo> loadGroup(const std::string& group_id);
    bool deleteGroup(const std::string& group_id);
    
    // 成员相关
    bool addGroupMember(const std::string& group_id, const std::string& username,
                       const std::string& role, int64_t joined_at);
    bool removeGroupMember(const std::string& group_id, const std::string& username);
    bool isGroupMember(const std::string& group_id, const std::string& username);
    int getGroupMemberCount(const std::string& group_id);
    std::vector<GroupMember> loadGroupMembers(const std::string& group_id);
    std::vector<UserGroupInfo> loadUserGroups(const std::string& username);
    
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

} // namespace group
} // namespace chat

#endif // CHAT_GROUP_DATABASE_MANAGER_H

