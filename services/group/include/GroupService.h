#ifndef CHAT_GROUP_GROUP_SERVICE_H
#define CHAT_GROUP_GROUP_SERVICE_H

#include <string>
#include <memory>
#include <atomic>

namespace grpc {
    class Server;
}

namespace chat {
namespace group {

class DatabaseManager;
class RedisClient;
class ConsulClient;
class GroupServiceImpl;

class GroupServer {
public:
    GroupServer(int grpc_port, const std::string& db_host, int db_port,
                 const std::string& db_name, const std::string& db_user,
                 const std::string& db_password, const std::string& redis_host,
                 int redis_port);
    ~GroupServer();
    
    bool start();
    void stop();
    void run();
    
private:
    int grpc_port_;
    std::unique_ptr<grpc::Server> grpc_server_;
    std::unique_ptr<DatabaseManager> db_mgr_;
    std::unique_ptr<RedisClient> redis_client_;
    std::unique_ptr<ConsulClient> consul_client_;
    std::unique_ptr<GroupServiceImpl> service_impl_;  // 保持服务实现对象存活
    
    std::atomic<bool> running_;
    
    void registerToConsul();
};

} // namespace group
} // namespace chat

#endif // CHAT_GROUP_GROUP_SERVICE_H

