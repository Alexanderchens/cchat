#ifndef CHAT_NOTIFICATION_SERVICE_H
#define CHAT_NOTIFICATION_SERVICE_H

#include <string>
#include <memory>
#include <grpcpp/grpcpp.h>
#include "NotificationServiceImpl.h"

namespace chat {
namespace notification {

class ConsulClient;

class NotificationServer {
public:
    NotificationServer(int grpc_port,
                       const std::string& redis_host, int redis_port);
    
    ~NotificationServer();
    
    bool start();
    void stop();
    void run();
    
private:
    int grpc_port_;
    std::string redis_host_;
    int redis_port_;
    
    std::unique_ptr<grpc::Server> server_;
    std::unique_ptr<NotificationServiceImpl> service_impl_;
    std::unique_ptr<ConsulClient> consul_client_;
    
    void registerToConsul();
};

} // namespace notification
} // namespace chat

#endif // CHAT_NOTIFICATION_SERVICE_H

