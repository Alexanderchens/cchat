#include "MessageService.h"
#include "MessageServiceImpl.h"
#include "DatabaseManager.h"
#include "RedisClient.h"
#include "MessageQueueProcessor.h"
#include "ConsulClient.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>

namespace chat {
namespace message {

MessageService::MessageService(int grpc_port, const std::string& db_host, int db_port,
                               const std::string& db_name, const std::string& db_user,
                               const std::string& db_password, const std::string& redis_host,
                               int redis_port)
    : grpc_port_(grpc_port)
    , running_(false) {
    
    // 初始化数据库管理器
    db_mgr_ = std::make_unique<DatabaseManager>(db_host, db_port, db_name, db_user, db_password);
    
    // 初始化Redis客户端
    redis_client_ = std::make_unique<RedisClient>(redis_host, redis_port);
    
    // 初始化消息队列处理器
    queue_processor_ = std::make_unique<MessageQueueProcessor>(redis_client_.get());
    
    // 初始化Consul客户端
    consul_client_ = std::make_unique<ConsulClient>("localhost", 8500);
}

MessageService::~MessageService() {
    stop();
}

bool MessageService::start() {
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
        MessageServiceImpl service_impl(db_mgr_.get(), redis_client_.get());
        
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
        
        // 启动消息队列处理器
        queue_processor_->start();
        
        // 注册到Consul
        registerToConsul();
        
        running_ = true;
        LOG_INFO("Message Service started successfully on " + server_address);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in MessageService::start(): " + std::string(e.what()));
        return false;
    }
}

void MessageService::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    if (queue_processor_) {
        queue_processor_->stop();
    }
    
    if (grpc_server_) {
        grpc_server_->Shutdown();
        grpc_server_.reset();
    }
    
    if (redis_client_) {
        redis_client_->disconnect();
    }
    
    LOG_INFO("Message Service stopped");
}

void MessageService::run() {
    LOG_INFO("Message Service is running, waiting for requests...");
    
    if (grpc_server_) {
        grpc_server_->Wait();
    }
}

void MessageService::registerToConsul() {
    // TODO: 实现Consul注册
    LOG_INFO("Registering to Consul...");
}

} // namespace message
} // namespace chat

