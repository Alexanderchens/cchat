#include "NotificationService.h"
#include "NotificationServiceImpl.h"
#include "RedisClient.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>

namespace chat {
namespace notification {

NotificationService::NotificationService(int grpc_port,
                                       const std::string& redis_host, int redis_port)
    : grpc_port_(grpc_port)
    , redis_host_(redis_host)
    , redis_port_(redis_port) {
}

NotificationService::~NotificationService() {
    stop();
}

bool NotificationService::start() {
    try {
        // 创建服务实现
        service_impl_ = std::make_unique<NotificationServiceImpl>(redis_host_, redis_port_);
        
        if (!service_impl_->initialize()) {
            LOG_ERROR("Failed to initialize Notification Service implementation");
            return false;
        }
        
        // 构建gRPC服务器
        grpc::ServerBuilder builder;
        std::string server_address = "0.0.0.0:" + std::to_string(grpc_port_);
        builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
        builder.RegisterService(service_impl_.get());
        
        server_ = builder.BuildAndStart();
        if (!server_) {
            LOG_ERROR("Failed to start gRPC server");
            return false;
        }
        
        LOG_INFO("Notification Service started successfully on " + server_address);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in NotificationService::start(): " + std::string(e.what()));
        return false;
    }
}

void NotificationService::stop() {
    if (server_) {
        server_->Shutdown();
        server_.reset();
    }
    service_impl_.reset();
}

void NotificationService::run() {
    if (server_) {
        server_->Wait();
    }
}

} // namespace notification
} // namespace chat

