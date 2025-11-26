#ifndef CHAT_MESSAGE_MESSAGE_SERVICE_H
#define CHAT_MESSAGE_MESSAGE_SERVICE_H

#include <string>
#include <memory>
#include <atomic>

namespace grpc {
    class Server;
}

namespace chat {
namespace message {

class DatabaseManager;
class RedisClient;
class MessageQueueProcessor;
class ConsulClient;

class MessageService {
public:
    MessageService(int grpc_port, const std::string& db_host, int db_port,
                   const std::string& db_name, const std::string& db_user,
                   const std::string& db_password, const std::string& redis_host,
                   int redis_port);
    ~MessageService();
    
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
    
    std::atomic<bool> running_;
    
    void registerToConsul();
};

} // namespace message
} // namespace chat

#endif // CHAT_MESSAGE_MESSAGE_SERVICE_H

