#ifndef CHAT_GATEWAY_GRPC_CLIENT_MANAGER_H
#define CHAT_GATEWAY_GRPC_CLIENT_MANAGER_H

#include <memory>
#include <string>
#include <vector>
#include <map>
#include <mutex>

// 包含protobuf生成的gRPC头文件
// 这些文件在build/common目录中生成
#include "auth.grpc.pb.h"
#include "message.grpc.pb.h"
#include "group.grpc.pb.h"
#include "user.grpc.pb.h"

namespace grpc {
    class Channel;
}

namespace chat {
namespace gateway {

class ConsulClient;

class GrpcClientManager {
public:
    GrpcClientManager();
    ~GrpcClientManager();
    
    // 获取服务客户端（返回shared_ptr）
    std::shared_ptr<chat::auth::AuthService::Stub> getAuthClient();
    std::shared_ptr<chat::message::MessageService::Stub> getMessageClient();
    std::shared_ptr<chat::group::GroupService::Stub> getGroupClient();
    std::shared_ptr<chat::user::UserService::Stub> getUserClient();
    
    // 服务发现和负载均衡
    void updateServiceEndpoints(const std::string& service_name,
                               const std::vector<std::string>& endpoints);
    
private:
    std::shared_ptr<ConsulClient> consul_client_;
    std::map<std::string, std::shared_ptr<grpc::Channel>> channels_;
    std::mutex channels_mutex_;
    
    std::shared_ptr<grpc::Channel> createChannel(const std::string& endpoint);
    std::string selectEndpoint(const std::string& service_name);
};

} // namespace gateway
} // namespace chat

#endif // CHAT_GATEWAY_GRPC_CLIENT_MANAGER_H

