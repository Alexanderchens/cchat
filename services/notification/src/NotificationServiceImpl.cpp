#include "NotificationServiceImpl.h"
#include "../include/RedisClient.h"
#include "Logger.h"
#include <sstream>
#include <ctime>
#include <random>
#include <iomanip>
#include <thread>
#include <chrono>
#include <google/protobuf/util/json_util.h>

namespace chat {
namespace notification {

NotificationServiceImpl::NotificationServiceImpl(const std::string& redis_host, int redis_port) {
    redis_client_ = std::make_unique<RedisClient>(redis_host, redis_port);
    // 初始化Redis连接
    if (!initialize()) {
        throw std::runtime_error("Failed to initialize NotificationServiceImpl");
    }
}

NotificationServiceImpl::~NotificationServiceImpl() {
    if (redis_client_) {
        redis_client_->disconnect();
    }
}

bool NotificationServiceImpl::initialize() {
    if (!redis_client_->connect()) {
        LOG_ERROR("Failed to connect to Redis");
        return false;
    }
    
    LOG_INFO("NotificationServiceImpl initialized successfully");
    return true;
}

std::string NotificationServiceImpl::generateNotificationId() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    std::ostringstream oss;
    oss << "notif_";
    oss << std::hex;
    for (int i = 0; i < 32; ++i) {
        oss << dis(gen);
    }
    return oss.str();
}

std::string NotificationServiceImpl::getUserNotificationQueueKey(const std::string& username) {
    return "notifications:queue:" + username;
}

std::string NotificationServiceImpl::getUserNotificationHistoryKey(const std::string& username) {
    return "notifications:history:" + username;
}

std::string NotificationServiceImpl::getNotificationKey(const std::string& notification_id) {
    return "notification:" + notification_id;
}

grpc::Status NotificationServiceImpl::SendNotification(grpc::ServerContext* context,
                                                     const chat::notification::SendNotificationRequest* request,
                                                     chat::notification::SendNotificationResponse* response) {
    try {
        if (request->target_user().empty()) {
            response->set_success(false);
            response->set_message("Target user is required");
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Target user is required");
        }
        
        // 生成通知ID
        std::string notification_id = generateNotificationId();
        
        // 创建通知消息
        NotificationMessage notification;
        notification.set_notification_id(notification_id);
        notification.set_type(request->type());
        notification.set_title(request->title());
        notification.set_content(request->content());
        notification.set_timestamp(request->timestamp() > 0 ? request->timestamp() : time(nullptr));
        notification.set_is_read(false);
        
        // 复制元数据
        for (const auto& pair : request->metadata()) {
            (*notification.mutable_metadata())[pair.first] = pair.second;
        }
        
        // 序列化为JSON
        std::string notification_json;
        google::protobuf::util::JsonPrintOptions options;
        options.preserve_proto_field_names = true;
        google::protobuf::util::MessageToJsonString(notification, &notification_json, options);
        
        // 推送到用户的通知队列
        std::string queue_key = getUserNotificationQueueKey(request->target_user());
        if (!redis_client_->pushNotification(queue_key, notification_json)) {
            response->set_success(false);
            response->set_message("Failed to push notification to queue");
            return grpc::Status(grpc::StatusCode::INTERNAL, "Failed to push notification");
        }
        
        // 保存到通知历史
        std::string history_key = getUserNotificationHistoryKey(request->target_user());
        redis_client_->addToList(history_key, notification_id);
        
        // 保存通知详情（24小时过期）
        std::string notification_key = getNotificationKey(notification_id);
        redis_client_->saveNotification(notification_key, notification_json, 86400);
        
        response->set_success(true);
        response->set_notification_id(notification_id);
        response->set_message("Notification sent successfully");
        
        LOG_INFO("Notification sent to " + request->target_user() + ": " + notification_id);
        return grpc::Status::OK;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in SendNotification: " + std::string(e.what()));
        response->set_success(false);
        response->set_message("Internal error");
        return grpc::Status(grpc::StatusCode::INTERNAL, "Internal error");
    }
}

grpc::Status NotificationServiceImpl::SubscribeNotifications(grpc::ServerContext* context,
                                                            const chat::notification::SubscribeNotificationsRequest* request,
                                                            grpc::ServerWriter<chat::notification::SubscribeNotificationsResponse>* writer) {
    try {
        if (request->username().empty()) {
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Username is required");
        }
        
        std::string queue_key = getUserNotificationQueueKey(request->username());
        
        // 持续监听通知队列
        while (!context->IsCancelled()) {
            // 从队列中弹出通知
            auto notifications = redis_client_->popNotifications(queue_key, 10);
            
            for (const auto& notification_json : notifications) {
                NotificationMessage notification;
                google::protobuf::util::JsonStringToMessage(notification_json, &notification);
                
                SubscribeNotificationsResponse response;
                *response.mutable_notification() = notification;
                
                if (!writer->Write(response)) {
                    LOG_INFO("Client disconnected from notification stream");
                    return grpc::Status::OK;
                }
            }
            
            // 短暂休眠避免CPU占用过高
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        return grpc::Status::OK;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in SubscribeNotifications: " + std::string(e.what()));
        return grpc::Status(grpc::StatusCode::INTERNAL, "Internal error");
    }
}

grpc::Status NotificationServiceImpl::GetNotificationHistory(grpc::ServerContext* context,
                                                             const chat::notification::GetNotificationHistoryRequest* request,
                                                             chat::notification::GetNotificationHistoryResponse* response) {
    try {
        if (request->username().empty()) {
            response->set_success(false);
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Username is required");
        }
        
        int limit = request->limit() > 0 ? request->limit() : 50;
        int offset = request->offset() > 0 ? request->offset() : 0;
        
        std::string history_key = getUserNotificationHistoryKey(request->username());
        
        // 获取通知ID列表
        int total = redis_client_->getListLength(history_key);
        int start = offset;
        int end = offset + limit - 1;
        
        auto notification_ids = redis_client_->getList(history_key, start, end);
        
        // 获取通知详情
        for (const auto& notification_id : notification_ids) {
            std::string notification_key = getNotificationKey(notification_id);
            std::string notification_json = redis_client_->getNotification(notification_key);
            
            if (!notification_json.empty()) {
                NotificationMessage notification;
                google::protobuf::util::JsonStringToMessage(notification_json, &notification);
                *response->add_notifications() = notification;
            }
        }
        
        response->set_success(true);
        response->set_total(total);
        
        return grpc::Status::OK;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in GetNotificationHistory: " + std::string(e.what()));
        response->set_success(false);
        return grpc::Status(grpc::StatusCode::INTERNAL, "Internal error");
    }
}

grpc::Status NotificationServiceImpl::MarkNotificationRead(grpc::ServerContext* context,
                                                          const chat::notification::MarkNotificationReadRequest* request,
                                                          chat::notification::MarkNotificationReadResponse* response) {
    try {
        if (request->username().empty() || request->notification_id().empty()) {
            response->set_success(false);
            response->set_message("Username and notification_id are required");
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Invalid parameters");
        }
        
        std::string notification_key = getNotificationKey(request->notification_id());
        std::string notification_json = redis_client_->getNotification(notification_key);
        
        if (notification_json.empty()) {
            response->set_success(false);
            response->set_message("Notification not found");
            return grpc::Status(grpc::StatusCode::NOT_FOUND, "Notification not found");
        }
        
        // 更新通知状态
        NotificationMessage notification;
        google::protobuf::util::JsonStringToMessage(notification_json, &notification);
        notification.set_is_read(true);
        
        // 保存回Redis
        google::protobuf::util::JsonPrintOptions options;
        options.preserve_proto_field_names = true;
        std::string updated_json;
        google::protobuf::util::MessageToJsonString(notification, &updated_json, options);
        
        redis_client_->saveNotification(notification_key, updated_json, 86400);
        
        response->set_success(true);
        response->set_message("Notification marked as read");
        
        return grpc::Status::OK;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in MarkNotificationRead: " + std::string(e.what()));
        response->set_success(false);
        response->set_message("Internal error");
        return grpc::Status(grpc::StatusCode::INTERNAL, "Internal error");
    }
}

} // namespace notification
} // namespace chat

