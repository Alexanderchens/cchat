#ifndef CHAT_MESSAGE_MESSAGE_SERVICE_IMPL_H
#define CHAT_MESSAGE_MESSAGE_SERVICE_IMPL_H

#include "message.grpc.pb.h"
#include <grpcpp/grpcpp.h>
// 包含完整的类定义，因为方法体中需要访问成员函数
// 使用相对路径避免与common/include/DatabaseManager.h冲突
#include "./DatabaseManager.h"
#include "./RedisClient.h"

namespace chat {
namespace message {

// 使用完全限定名避免与protobuf生成的类冲突
class MessageServiceImpl : public ::chat::message::MessageService::Service {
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

