#ifndef CHAT_MESSAGE_MESSAGE_SERVICE_H
#define CHAT_MESSAGE_MESSAGE_SERVICE_H

#include <string>
#include <memory>
#include <atomic>

// 注意：必须在命名空间外包含这些头文件，避免命名空间污染
#include "DatabaseManager.h"
#include "RedisClient.h"

namespace grpc {
    class Server;
}

namespace chat {
namespace message {

// 前向声明
class MessageQueueProcessor;
class ConsulClient;
class MessageServiceImpl;

class MessageServer {
public:
    MessageServer(int grpc_port, const std::string& db_host, int db_port,
                   const std::string& db_name, const std::string& db_user,
                   const std::string& db_password, const std::string& redis_host,
                   int redis_port);
    ~MessageServer();
    
    bool start();
    void stop();
    void run();
    
private:
    int grpc_port_;
    std::unique_ptr<grpc::Server> grpc_server_;
    std::unique_ptr<DatabaseManager> db_mgr_;
    std::unique_ptr<RedisClient> redis_client_;
    std::unique_ptr<MessageQueueProcessor> queue_processor_;
    std::unique_ptr<ConsulClient> consul_client_;
    std::unique_ptr<MessageServiceImpl> service_impl_;  // 保持服务实现对象存活
    
    std::atomic<bool> running_;
    
    void registerToConsul();
};

} // namespace message
} // namespace chat

#endif // CHAT_MESSAGE_MESSAGE_SERVICE_H

