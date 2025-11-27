#include "GrpcClientManager.h"
#include "ConsulClient.h"
#include "Logger.h"
#include <grpcpp/grpcpp.h>
#include "auth.grpc.pb.h"
#include "message.grpc.pb.h"
#include "group.grpc.pb.h"
#include "user.grpc.pb.h"

namespace chat {
namespace gateway {

GrpcClientManager::GrpcClientManager() {
    consul_client_ = std::make_shared<ConsulClient>("localhost", 8500);
    
    // 定期从Consul更新服务端点（可以启动一个后台线程）
    // 目前采用按需发现的方式，在selectEndpoint中调用
}

GrpcClientManager::~GrpcClientManager() {
}

std::shared_ptr<grpc::Channel> GrpcClientManager::createChannel(const std::string& endpoint) {
    grpc::ChannelArguments args;
    args.SetInt("grpc.keepalive_time_ms", 30000);
    args.SetInt("grpc.keepalive_timeout_ms", 5000);
    args.SetInt("grpc.keepalive_permit_without_calls", 1);
    
    return grpc::CreateCustomChannel(endpoint, grpc::InsecureChannelCredentials(), args);
}

std::string GrpcClientManager::selectEndpoint(const std::string& service_name) {
    // 从Consul获取服务实例列表并选择
    if (consul_client_) {
        auto instances = consul_client_->discoverService(service_name);
        if (!instances.empty()) {
            // 简单的负载均衡：选择第一个健康的实例
            for (const auto& instance : instances) {
                if (instance.healthy) {
                    std::string endpoint = instance.address + ":" + std::to_string(instance.port);
                    LOG_INFO("Selected endpoint for " + service_name + ": " + endpoint);
                    return endpoint;
                }
            }
        }
    }
    
    // 如果Consul不可用或没有找到实例，使用默认地址
    if (service_name == "auth-service") {
        return "localhost:50052";
    } else if (service_name == "message-service") {
        return "localhost:50053";
    } else if (service_name == "group-service") {
        return "localhost:50054";
    } else if (service_name == "user-service") {
        return "localhost:50055";
    }
    return "localhost:50052";
}

std::shared_ptr<chat::auth::AuthService::Stub> GrpcClientManager::getAuthClient() {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    
    std::string endpoint = selectEndpoint("auth-service");
    auto it = channels_.find(endpoint);
    if (it == channels_.end()) {
        channels_[endpoint] = createChannel(endpoint);
    }
    
    return chat::auth::AuthService::NewStub(channels_[endpoint]);
}

std::shared_ptr<chat::message::MessageService::Stub> GrpcClientManager::getMessageClient() {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    
    std::string endpoint = selectEndpoint("message-service");
    auto it = channels_.find(endpoint);
    if (it == channels_.end()) {
        channels_[endpoint] = createChannel(endpoint);
    }
    
    return chat::message::MessageService::NewStub(channels_[endpoint]);
}

std::shared_ptr<chat::group::GroupService::Stub> GrpcClientManager::getGroupClient() {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    
    std::string endpoint = selectEndpoint("group-service");
    auto it = channels_.find(endpoint);
    if (it == channels_.end()) {
        channels_[endpoint] = createChannel(endpoint);
    }
    
    return chat::group::GroupService::NewStub(channels_[endpoint]);
}

std::shared_ptr<chat::user::UserService::Stub> GrpcClientManager::getUserClient() {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    
    std::string endpoint = selectEndpoint("user-service");
    auto it = channels_.find(endpoint);
    if (it == channels_.end()) {
        channels_[endpoint] = createChannel(endpoint);
    }
    
    return chat::user::UserService::NewStub(channels_[endpoint]);
}

void GrpcClientManager::updateServiceEndpoints(const std::string& service_name,
                                               const std::vector<std::string>& endpoints) {
    // 更新服务端点列表（从Consul发现的服务实例）
    std::lock_guard<std::mutex> lock(channels_mutex_);
    
    // 清除旧的通道
    for (auto it = channels_.begin(); it != channels_.end();) {
        if (it->first.find(service_name) != std::string::npos) {
            it = channels_.erase(it);
        } else {
            ++it;
        }
    }
    
    // 为新的端点创建通道
    for (const auto& endpoint : endpoints) {
        std::string key = service_name + ":" + endpoint;
        channels_[key] = createChannel(endpoint);
    }
    
    LOG_INFO("Updated " + std::to_string(endpoints.size()) + " endpoints for service: " + service_name);
}

} // namespace gateway
} // namespace chat

