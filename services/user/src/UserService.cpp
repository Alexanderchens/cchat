#include "UserService.h"
#include "UserServiceImpl.h"
#include "DatabaseManager.h"
#include "RedisClient.h"
#include "ConsulClient.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>
#include <vector>

namespace chat {
namespace user {

UserServer::UserServer(int grpc_port, const std::string& db_host, int db_port,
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
    // 初始化Consul客户端
    consul_client_ = std::make_unique<ConsulClient>("localhost", 8500);
}

UserServer::~UserServer() {
    stop();
}

bool UserServer::start() {
    try {
        // 创建服务实现（构造函数中会自动初始化）
        service_impl_ = std::make_unique<UserServiceImpl>(
            db_host_, db_port_, db_name_, db_user_, db_password_,
            redis_host_, redis_port_
        );
        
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
        
        // 注册到Consul
        registerToConsul();
        
        LOG_INFO("User Service started successfully on " + server_address);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in UserServer::start(): " + std::string(e.what()));
        return false;
    }
}

void UserServer::stop() {
    if (server_) {
        server_->Shutdown();
        server_.reset();
    }
    service_impl_.reset();
}

void UserServer::run() {
    if (server_) {
        server_->Wait();
    }
}

void UserServer::registerToConsul() {
    if (!consul_client_) {
        LOG_WARN("ConsulClient not initialized, skipping registration");
        return;
    }
    
    std::string host = "localhost";
    int port = grpc_port_;
    std::string service_id = "user-service-1";
    std::string service_name = "user-service";
    
    std::vector<std::string> tags = {"user", "grpc"};
    
    if (consul_client_->registerService(service_name, service_id, host, port, tags)) {
        LOG_INFO("Successfully registered User Service to Consul");
    } else {
        LOG_WARN("Failed to register User Service to Consul (Consul may not be running, this is OK)");
    }
}

} // namespace user
} // namespace chat

