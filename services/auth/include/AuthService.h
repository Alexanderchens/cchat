#ifndef CHAT_AUTH_AUTH_SERVICE_H
#define CHAT_AUTH_AUTH_SERVICE_H

#include <string>
#include <memory>
#include <atomic>

namespace grpc {
    class Server;
}

namespace chat {
namespace common {
    class DatabaseManager;
    class RedisClient;
}

namespace auth {
class SessionManager;
class ConsulClient;
class AuthServiceImpl;

class AuthServer {
public:
    AuthServer(int grpc_port, const std::string& db_host, int db_port,
                const std::string& db_name, const std::string& db_user,
                const std::string& db_password, const std::string& redis_host,
                int redis_port);
    ~AuthServer();
    
    bool start();
    void stop();
    void run();
    
private:
    int grpc_port_;
    std::unique_ptr<grpc::Server> grpc_server_;
    std::unique_ptr<chat::common::DatabaseManager> db_mgr_;
    std::unique_ptr<chat::common::RedisClient> redis_client_;
    std::unique_ptr<SessionManager> session_mgr_;
    std::unique_ptr<ConsulClient> consul_client_;
    std::unique_ptr<AuthServiceImpl> service_impl_;  // 保持服务实现对象存活
    
    std::atomic<bool> running_;
    
    void registerToConsul();
};

} // namespace auth
} // namespace chat

#endif // CHAT_AUTH_AUTH_SERVICE_H

