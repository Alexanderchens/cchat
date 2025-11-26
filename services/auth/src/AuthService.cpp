#include "AuthService.h"
#include "AuthServiceImpl.h"
#include "DatabaseManager.h"
#include "RedisClient.h"
#include "SessionManager.h"
#include "ConsulClient.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>
#include <ctime>

namespace chat {
namespace auth {

AuthService::AuthService(int grpc_port, const std::string& db_host, int db_port,
                         const std::string& db_name, const std::string& db_user,
                         const std::string& db_password, const std::string& redis_host,
                         int redis_port)
    : grpc_port_(grpc_port)
    , running_(false) {
    
    // 初始化数据库管理器
    db_mgr_ = std::make_unique<DatabaseManager>(db_host, db_port, db_name, db_user, db_password);
    
    // 初始化Redis客户端
    redis_client_ = std::make_unique<RedisClient>(redis_host, redis_port);
    
    // 初始化Session管理器
    session_mgr_ = std::make_unique<SessionManager>(redis_client_.get());
    
    // 初始化Consul客户端
    consul_client_ = std::make_unique<ConsulClient>("localhost", 8500);
}

AuthService::~AuthService() {
    stop();
}

bool AuthService::start() {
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
        
        // 创建gRPC服务实现
        AuthServiceImpl service_impl(db_mgr_.get(), session_mgr_.get());
        
        // 构建gRPC服务器
        grpc::ServerBuilder builder;
        std::string server_address = "0.0.0.0:" + std::to_string(grpc_port_);
        builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
        builder.RegisterService(&service_impl);
        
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
        LOG_ERROR("Exception in AuthService::start(): " + std::string(e.what()));
        return false;
    }
}

void AuthService::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    if (grpc_server_) {
        grpc_server_->Shutdown();
        grpc_server_.reset();
    }
    
    if (redis_client_) {
        redis_client_->disconnect();
    }
    
    LOG_INFO("Auth Service stopped");
}

void AuthService::run() {
    LOG_INFO("Auth Service is running, waiting for requests...");
    
    if (grpc_server_) {
        grpc_server_->Wait();
    }
}

void AuthService::registerToConsul() {
    // TODO: 实现Consul注册
    LOG_INFO("Registering to Consul...");
    // consul_client_->registerService("auth-service", "auth-1", "localhost", grpc_port_);
}

} // namespace auth
} // namespace chat

