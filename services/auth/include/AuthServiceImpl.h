#ifndef CHAT_AUTH_AUTH_SERVICE_IMPL_H
#define CHAT_AUTH_AUTH_SERVICE_IMPL_H

#include "auth.grpc.pb.h"
#include <grpcpp/grpcpp.h>
// 包含完整的类定义，因为方法体中需要访问成员函数
#include "DatabaseManager.h"
#include "SessionManager.h"

namespace chat {
namespace common {
    class DatabaseManager;
}

namespace auth {

class AuthServiceImpl : public chat::auth::AuthService::Service {
public:
    AuthServiceImpl(chat::common::DatabaseManager* db_mgr, SessionManager* session_mgr);
    
    grpc::Status Register(grpc::ServerContext* context,
                         const chat::auth::RegisterRequest* request,
                         chat::auth::RegisterResponse* response) override;
    
    grpc::Status Login(grpc::ServerContext* context,
                      const chat::auth::LoginRequest* request,
                      chat::auth::LoginResponse* response) override;
    
    grpc::Status Logout(grpc::ServerContext* context,
                       const chat::auth::LogoutRequest* request,
                       chat::auth::LogoutResponse* response) override;
    
    grpc::Status ValidateToken(grpc::ServerContext* context,
                               const chat::auth::ValidateTokenRequest* request,
                               chat::auth::ValidateTokenResponse* response) override;
    
private:
    chat::common::DatabaseManager* db_mgr_;
    SessionManager* session_mgr_;
    
    std::string hashPassword(const std::string& password, const std::string& salt);
    std::string generateSalt();
    std::string generateToken(const std::string& username);
};

} // namespace auth
} // namespace chat

#endif // CHAT_AUTH_AUTH_SERVICE_IMPL_H

