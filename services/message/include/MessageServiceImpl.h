#ifndef CHAT_MESSAGE_MESSAGE_SERVICE_IMPL_H
#define CHAT_MESSAGE_MESSAGE_SERVICE_IMPL_H

#include "message.grpc.pb.h"
#include <grpcpp/grpcpp.h>

namespace chat {
namespace message {

class DatabaseManager;
class RedisClient;

class MessageServiceImpl : public chat::message::MessageService::Service {
public:
    MessageServiceImpl(DatabaseManager* db_mgr, RedisClient* redis_client);
    
    grpc::Status SendMessage(grpc::ServerContext* context,
                            const chat::message::SendMessageRequest* request,
                            chat::message::SendMessageResponse* response) override;
    
    grpc::Status GetMessageHistory(grpc::ServerContext* context,
                                   const chat::message::GetHistoryRequest* request,
                                   chat::message::GetHistoryResponse* response) override;
    
    grpc::Status PushMessage(grpc::ServerContext* context,
                             const chat::message::PushMessageRequest* request,
                             grpc::ServerWriter<chat::message::HistoryMessage>* writer) override;
    
private:
    DatabaseManager* db_mgr_;
    RedisClient* redis_client_;
    
    std::string generateMessageId();
    bool routePrivateMessage(const chat::message::SendMessageRequest& request);
    bool routeGroupMessage(const chat::message::SendMessageRequest& request);
    void saveMessageToQueue(const std::string& message_data);
};

} // namespace message
} // namespace chat

#endif // CHAT_MESSAGE_MESSAGE_SERVICE_IMPL_H

