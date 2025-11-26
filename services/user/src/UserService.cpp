#include "UserService.h"
#include "UserServiceImpl.h"
#include "DatabaseManager.h"
#include "RedisClient.h"
#include "ConsulClient.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>

namespace chat {
namespace user {

UserService::UserService(int grpc_port, const std::string& db_host, int db_port,
                         const std::string& db_name, const std::string& db_user,
                         const std::string& db_password, const std::string& redis_host,
                         int redis_port)
    : grpc_port_(grpc_port)
    , db_host_(db_host)
    , db_port_(db_port)
    , db_name_(db_name)
    , db_user_(db_user)
    , db_password_(db_password)
    , redis_host_(redis_host)
    , redis_port_(redis_port) {
}

UserService::~UserService() {
    stop();
}

bool UserService::start() {
    try {
        // 创建服务实现
        service_impl_ = std::make_unique<UserServiceImpl>(
            db_host_, db_port_, db_name_, db_user_, db_password_,
            redis_host_, redis_port_
        );
        
        if (!service_impl_->initialize()) {
            LOG_ERROR("Failed to initialize User Service implementation");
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
        
        LOG_INFO("User Service started successfully on " + server_address);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in UserService::start(): " + std::string(e.what()));
        return false;
    }
}

void UserService::stop() {
    if (server_) {
        server_->Shutdown();
        server_.reset();
    }
    service_impl_.reset();
}

void UserService::run() {
    if (server_) {
        server_->Wait();
    }
}

} // namespace user
} // namespace chat

