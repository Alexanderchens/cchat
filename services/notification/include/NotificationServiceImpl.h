#ifndef CHAT_NOTIFICATION_SERVICE_IMPL_H
#define CHAT_NOTIFICATION_SERVICE_IMPL_H

#include <grpcpp/grpcpp.h>
#include "notification.grpc.pb.h"
#include "../include/RedisClient.h"
#include "Logger.h"
#include <string>
#include <memory>

namespace chat {
namespace notification {

class NotificationServiceImpl final : public chat::notification::NotificationService::Service {
public:
    NotificationServiceImpl(const std::string& redis_host, int redis_port);
    
    ~NotificationServiceImpl();
    
    grpc::Status SendNotification(grpc::ServerContext* context,
                                  const chat::notification::SendNotificationRequest* request,
                                  chat::notification::SendNotificationResponse* response) override;
    
    grpc::Status SubscribeNotifications(grpc::ServerContext* context,
                                       const chat::notification::SubscribeNotificationsRequest* request,
                                       grpc::ServerWriter<chat::notification::SubscribeNotificationsResponse>* writer) override;
    
    grpc::Status GetNotificationHistory(grpc::ServerContext* context,
                                        const chat::notification::GetNotificationHistoryRequest* request,
                                        chat::notification::GetNotificationHistoryResponse* response) override;
    
    grpc::Status MarkNotificationRead(grpc::ServerContext* context,
                                      const chat::notification::MarkNotificationReadRequest* request,
                                      chat::notification::MarkNotificationReadResponse* response) override;

private:
    std::unique_ptr<RedisClient> redis_client_;
    
    bool initialize();
    std::string generateNotificationId();
    std::string getUserNotificationQueueKey(const std::string& username);
    std::string getUserNotificationHistoryKey(const std::string& username);
    std::string getNotificationKey(const std::string& notification_id);
};

} // namespace notification
} // namespace chat

#endif // CHAT_NOTIFICATION_SERVICE_IMPL_H

