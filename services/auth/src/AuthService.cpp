#include "AuthService.h"
#include "../../common/include/DatabaseManager.h"
#include "../../common/include/RedisClient.h"
#include "../include/SessionManager.h"
#include "../include/ConsulClient.h"
#include "AuthServiceImpl.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>
#include <ctime>

namespace chat {
namespace auth {

AuthServer::AuthServer(int grpc_port, const std::string& db_host, int db_port,
                         const std::string& db_name, const std::string& db_user,
                         const std::string& db_password, const std::string& redis_host,
                         int redis_port)
    : grpc_port_(grpc_port)
    , running_(false)
    , service_impl_(nullptr) {
    
    // 初始化数据库管理器
    db_mgr_ = std::make_unique<chat::common::DatabaseManager>(db_host, db_port, db_name, db_user, db_password);
    
    // 初始化Redis客户端
    redis_client_ = std::make_unique<chat::common::RedisClient>(redis_host, redis_port);
    
    // 初始化Session管理器
    session_mgr_ = std::make_unique<SessionManager>(redis_client_.get());
    
    // 初始化Consul客户端
    consul_client_ = std::make_unique<ConsulClient>("localhost", 8500);
}

AuthServer::~AuthServer() {
    stop();
}

bool AuthServer::start() {
    try {
        // 初始化数据库
        if (!db_mgr_->initialize()) {
            LOG_ERROR("Failed to initialize database");
            return false;
        }
        
        // 连接Redis
        if (!redis_client_->connect()) {
            LOG_ERROR("Failed to connect to Redis");
            return false;
        }
        
        // 创建gRPC服务实现（作为成员变量，确保在整个服务生命周期内存活）
        service_impl_ = std::make_unique<AuthServiceImpl>(db_mgr_.get(), session_mgr_.get());
        
        // 构建gRPC服务器
        grpc::ServerBuilder builder;
        std::string server_address = "0.0.0.0:" + std::to_string(grpc_port_);
        builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
        builder.RegisterService(service_impl_.get());
        
        grpc_server_ = builder.BuildAndStart();
        if (!grpc_server_) {
            LOG_ERROR("Failed to start gRPC server");
            return false;
        }
        
        // 注册到Consul
        registerToConsul();
        
        running_ = true;
        LOG_INFO("Auth Service started successfully on " + server_address);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in AuthServer::start(): " + std::string(e.what()));
        return false;
    }
}

void AuthServer::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    if (grpc_server_) {
        grpc_server_->Shutdown();
        grpc_server_.reset();
    }
    
    // 先关闭gRPC服务器，再销毁服务实现
    service_impl_.reset();
    
    if (redis_client_) {
        redis_client_->disconnect();
    }
    
    LOG_INFO("Auth Service stopped");
}

void AuthServer::run() {
    LOG_INFO("Auth Service is running, waiting for requests...");
    
    if (grpc_server_) {
        grpc_server_->Wait();
    }
}

void AuthServer::registerToConsul() {
    if (!consul_client_) {
        LOG_WARN("ConsulClient not initialized, skipping registration");
        return;
    }
    
    std::string host = "localhost";
    int port = grpc_port_;
    std::string service_id = "auth-service-1";
    std::string service_name = "auth-service";
    
    std::vector<std::string> tags = {"auth", "grpc"};
    
    if (consul_client_->registerService(service_name, service_id, host, port, tags)) {
        LOG_INFO("Successfully registered Auth Service to Consul");
    } else {
        LOG_WARN("Failed to register Auth Service to Consul (Consul may not be running, this is OK)");
    }
}

} // namespace auth
} // namespace chat

