#ifndef CHAT_USER_SERVICE_H
#define CHAT_USER_SERVICE_H

#include <string>
#include <memory>
#include <grpcpp/grpcpp.h>
#include "UserServiceImpl.h"

namespace chat {
namespace user {

class ConsulClient;

class UserServer {
public:
    UserServer(int grpc_port,
                const std::string& db_host, int db_port,
                const std::string& db_name, const std::string& db_user, const std::string& db_password,
                const std::string& redis_host, int redis_port);
    
    ~UserServer();
    
    bool start();
    void stop();
    void run();
    
private:
    int grpc_port_;
    std::string db_host_;
    int db_port_;
    std::string db_name_;
    std::string db_user_;
    std::string db_password_;
    std::string redis_host_;
    int redis_port_;
    
    std::unique_ptr<grpc::Server> server_;
    std::unique_ptr<UserServiceImpl> service_impl_;
    std::unique_ptr<ConsulClient> consul_client_;
    
    void registerToConsul();
};

} // namespace user
} // namespace chat

#endif // CHAT_USER_SERVICE_H

