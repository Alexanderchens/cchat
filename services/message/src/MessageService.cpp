// 先包含完整的类定义（必须在MessageService.h之前，因为MessageService.h使用了std::unique_ptr）
// 注意：必须按照依赖顺序包含，RedisClient 必须在 MessageQueueProcessor 之前
#include "DatabaseManager.h"
#include "RedisClient.h"
#include "MessageQueueProcessor.h"  // MessageQueueProcessor 依赖 RedisClient
#include "ConsulClient.h"
// 然后包含MessageService.h（它只有前向声明）
#include "MessageService.h"
// 最后包含MessageServiceImpl（它包含protobuf头文件）
#include "MessageServiceImpl.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>

namespace chat {
namespace message {

MessageServer::MessageServer(int grpc_port, const std::string& db_host, int db_port,
                               const std::string& db_name, const std::string& db_user,
                               const std::string& db_password, const std::string& redis_host,
                               int redis_port)
    : grpc_port_(grpc_port)
    , running_(false)
    , service_impl_(nullptr) {
    
    // 初始化数据库管理器
    db_mgr_ = std::make_unique<DatabaseManager>(db_host, db_port, db_name, db_user, db_password);
    
    // 初始化Redis客户端
    redis_client_ = std::make_unique<RedisClient>(redis_host, redis_port);
    
    // 初始化消息队列处理器
    queue_processor_ = std::make_unique<MessageQueueProcessor>(redis_client_.get());
    
    // 初始化Consul客户端
    consul_client_ = std::make_unique<ConsulClient>("localhost", 8500);
}

MessageServer::~MessageServer() {
    stop();
}

bool MessageServer::start() {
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
        service_impl_ = std::make_unique<MessageServiceImpl>(db_mgr_.get(), redis_client_.get());
        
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

void MessageServer::stop() {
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
    
    if (queue_processor_) {
        queue_processor_->stop();
    }
    
    if (redis_client_) {
        redis_client_->disconnect();
    }
    
    LOG_INFO("Message Service stopped");
}

void MessageServer::run() {
    LOG_INFO("Message Service is running, waiting for requests...");
    
    if (grpc_server_) {
        grpc_server_->Wait();
    }
}

void MessageServer::registerToConsul() {
    if (!consul_client_) {
        LOG_WARN("ConsulClient not initialized, skipping registration");
        return;
    }
    
    std::string host = "localhost";
    int port = grpc_port_;
    std::string service_id = "message-service-1";
    std::string service_name = "message-service";
    
    std::vector<std::string> tags = {"message", "grpc"};
    
    if (consul_client_->registerService(service_name, service_id, host, port, tags)) {
        LOG_INFO("Successfully registered Message Service to Consul");
    } else {
        LOG_WARN("Failed to register Message Service to Consul (Consul may not be running, this is OK)");
    }
}

} // namespace message
} // namespace chat

