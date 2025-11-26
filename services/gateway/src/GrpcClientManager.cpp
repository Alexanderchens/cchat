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
    // TODO: 从Consul获取服务实例列表并选择
    // 目前返回默认地址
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
    // TODO: 更新服务端点列表
    LOG_INFO("Updating endpoints for service: " + service_name);
}

} // namespace gateway
} // namespace chat

