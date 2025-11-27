#ifndef CHAT_USER_SERVICE_IMPL_H
#define CHAT_USER_SERVICE_IMPL_H

#include <grpcpp/grpcpp.h>
#include "user.grpc.pb.h"
#include "../include/DatabaseManager.h"
#include "../include/RedisClient.h"
#include "Logger.h"

namespace chat {
namespace user {

class UserServiceImpl final : public chat::user::UserService::Service {
public:
    UserServiceImpl(const std::string& db_host, int db_port,
                   const std::string& db_name, const std::string& db_user, const std::string& db_password,
                   const std::string& redis_host, int redis_port);
    
    ~UserServiceImpl();
    
    grpc::Status GetUserInfo(grpc::ServerContext* context,
                             const chat::user::GetUserInfoRequest* request,
                             chat::user::GetUserInfoResponse* response) override;
    
    grpc::Status UpdateUserInfo(grpc::ServerContext* context,
                                const chat::user::UpdateUserInfoRequest* request,
                                chat::user::UpdateUserInfoResponse* response) override;
    
    grpc::Status GetOnlineUsers(grpc::ServerContext* context,
                                const chat::user::GetOnlineUsersRequest* request,
                                chat::user::GetOnlineUsersResponse* response) override;
    
    grpc::Status UpdateUserStatus(grpc::ServerContext* context,
                                  const chat::user::UpdateUserStatusRequest* request,
                                  chat::user::UpdateUserStatusResponse* response) override;

private:
    std::unique_ptr<DatabaseManager> db_manager_;
    std::unique_ptr<RedisClient> redis_client_;
    
    bool initialize();
};

} // namespace user
} // namespace chat

#endif // CHAT_USER_SERVICE_IMPL_H

