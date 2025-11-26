#include "GroupService.h"
#include "GroupServiceImpl.h"
#include "DatabaseManager.h"
#include "RedisClient.h"
#include "ConsulClient.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>

namespace chat {
namespace group {

GroupService::GroupService(int grpc_port, const std::string& db_host, int db_port,
                          const std::string& db_name, const std::string& db_user,
                          const std::string& db_password, const std::string& redis_host,
                          int redis_port)
    : grpc_port_(grpc_port)
    , running_(false) {
    
    // 初始化数据库管理器
    db_mgr_ = std::make_unique<DatabaseManager>(db_host, db_port, db_name, db_user, db_password);
    
    // 初始化Redis客户端
    redis_client_ = std::make_unique<RedisClient>(redis_host, redis_port);
    
    // 初始化Consul客户端
    consul_client_ = std::make_unique<ConsulClient>("localhost", 8500);
}

GroupService::~GroupService() {
    stop();
}

bool GroupService::start() {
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
        GroupServiceImpl service_impl(db_mgr_.get(), redis_client_.get());
        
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
        LOG_INFO("Group Service started successfully on " + server_address);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in GroupService::start(): " + std::string(e.what()));
        return false;
    }
}

void GroupService::stop() {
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
    
    LOG_INFO("Group Service stopped");
}

void GroupService::run() {
    LOG_INFO("Group Service is running, waiting for requests...");
    
    if (grpc_server_) {
        grpc_server_->Wait();
    }
}

void GroupService::registerToConsul() {
    // TODO: 实现Consul注册
    LOG_INFO("Registering to Consul...");
}

} // namespace group
} // namespace chat

