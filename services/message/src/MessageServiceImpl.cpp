// 先包含Message.h
#include "Message.h"  // 需要chat::common::Message
// 然后包含MessageServiceImpl.h（它已经包含了DatabaseManager.h和RedisClient.h）
#include "MessageServiceImpl.h"
#include "Logger.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <algorithm>

namespace chat {
namespace message {

MessageServiceImpl::MessageServiceImpl(DatabaseManager* db_mgr, RedisClient* redis_client)
    : db_mgr_(db_mgr)
    , redis_client_(redis_client) {
}

std::string MessageServiceImpl::generateMessageId() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    std::ostringstream oss;
    oss << "msg_";
    oss << std::hex;
    for (int i = 0; i < 32; ++i) {
        oss << dis(gen);
    }
    return oss.str();
}

grpc::Status MessageServiceImpl::SendMessage(grpc::ServerContext* context,
                                             const chat::message::SendMessageRequest* request,
                                             chat::message::SendMessageResponse* response) {
    LOG_INFO("SendMessage request from '" + request->from_user() + "' to '" + 
             (request->type() == chat::message::MessageType::PRIVATE_MESSAGE ? request->to_user() : request->group_id()) + "'");
    
    // 生成消息ID
    std::string message_id = generateMessageId();
    
    // 保存消息到数据库（异步）
    bool saved = false;
    if (request->type() == chat::message::MessageType::PRIVATE_MESSAGE) {
        saved = db_mgr_->saveMessage(message_id, request->type(), request->from_user(),
                                    request->to_user(), "", request->content(),
                                    request->timestamp());
    } else if (request->type() == chat::message::MessageType::GROUP_MESSAGE) {
        saved = db_mgr_->saveMessage(message_id, request->type(), request->from_user(),
                                    "", request->group_id(), request->content(),
                                    request->timestamp());
    }
    
    if (!saved) {
        LOG_ERROR("Failed to save message to database");
        // 继续处理，即使数据库保存失败
    }
    
    // 将消息加入队列等待推送
    std::ostringstream oss;
    oss << message_id << "|" << request->from_user() << "|";
    if (request->type() == chat::message::MessageType::PRIVATE_MESSAGE) {
        oss << request->to_user() << "||" << request->content();
    } else {
        oss << "|" << request->group_id() << "|" << request->content();
    }
    oss << "|" << request->timestamp() << "|" << static_cast<int>(request->type());
    
    saveMessageToQueue(oss.str());
    
    response->set_success(true);
    response->set_message("Message sent successfully");
    response->set_message_id(message_id);
    
    return grpc::Status::OK;
}

grpc::Status MessageServiceImpl::GetMessageHistory(grpc::ServerContext* context,
                                                   const chat::message::GetHistoryRequest* request,
                                                   chat::message::GetHistoryResponse* response) {
    LOG_INFO("GetMessageHistory request from " + request->from_user());
    
    std::vector<chat::common::Message> messages;
    
    if (!request->group_id().empty()) {
        // 群组消息历史
        messages = db_mgr_->loadGroupMessageHistory(request->group_id(), request->limit());
    } else {
        // 私聊消息历史
        messages = db_mgr_->loadMessageHistory(request->from_user(), request->to_user(),
                                              request->limit());
    }
    
    // 反转顺序（从旧到新）
    std::reverse(messages.begin(), messages.end());
    
    response->set_success(true);
    for (const auto& msg : messages) {
        auto* history_msg = response->add_messages();
        history_msg->set_message_id(msg.getMessageId());
        history_msg->set_from_user(msg.getFrom());
        history_msg->set_to_user(msg.getTo());
        history_msg->set_content(msg.getContent());
        history_msg->set_timestamp(msg.getTimestamp());
        
        // 判断消息类型
        if (msg.getType() == chat::common::MessageType::PRIVATE_MESSAGE) {
            history_msg->set_type(chat::message::MessageType::PRIVATE_MESSAGE);
        } else if (msg.getType() == chat::common::MessageType::GROUP_MESSAGE) {
            history_msg->set_type(chat::message::MessageType::GROUP_MESSAGE);
            history_msg->set_group_id(msg.getTo()); // group_id在to字段
        }
    }
    
    return grpc::Status::OK;
}

grpc::Status MessageServiceImpl::PushMessage(grpc::ServerContext* context,
                                             const chat::message::PushMessageRequest* request,
                                             grpc::ServerWriter<chat::message::HistoryMessage>* writer) {
    // TODO: 实现流式推送消息
    // 这里可以从Redis队列中读取消息并推送给客户端
    LOG_INFO("PushMessage request for " + request->to_user());
    
    // 示例：从队列中读取消息
    // 实际实现需要从Redis队列中持续读取
    
    return grpc::Status::OK;
}

bool MessageServiceImpl::routePrivateMessage(const chat::message::SendMessageRequest& request) {
    // 私聊消息路由逻辑
    // 这里可以通知Gateway Service推送消息
    return true;
}

bool MessageServiceImpl::routeGroupMessage(const chat::message::SendMessageRequest& request) {
    // 群组消息路由逻辑
    // 需要获取群组成员列表并通知Gateway Service推送
    return true;
}

void MessageServiceImpl::saveMessageToQueue(const std::string& message_data) {
    // 将消息保存到Redis队列
    std::string queue_key = "message_queue";
    if (!redis_client_->lpush(queue_key, message_data)) {
        LOG_ERROR("Failed to push message to queue");
    }
}

} // namespace message
} // namespace chat

