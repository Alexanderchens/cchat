#ifndef CHAT_GATEWAY_GATEWAY_SERVICE_H
#define CHAT_GATEWAY_GATEWAY_SERVICE_H

#include <string>
#include <thread>
#include <vector>
#include <memory>
#include <atomic>

namespace chat {
namespace gateway {

class ServerSocket;
class ConnectionManager;
class GrpcClientManager;
class ConsulClient;

class GatewayService {
public:
    GatewayService(int tcp_port, int grpc_port);
    ~GatewayService();
    
    bool start();
    void stop();
    void run();
    
private:
    int tcp_port_;
    int grpc_port_;
    std::unique_ptr<ServerSocket> server_socket_;
    std::unique_ptr<ConnectionManager> conn_mgr_;
    std::unique_ptr<GrpcClientManager> grpc_client_mgr_;
    std::unique_ptr<ConsulClient> consul_client_;
    
    std::atomic<bool> running_;
    std::vector<std::thread> worker_threads_;
    
    void registerToConsul();
    void handleClientConnection(std::shared_ptr<class ClientConnection> conn);
    void processClientMessages(std::shared_ptr<class ClientConnection> conn);
    void handleMessage(const chat::common::Message& msg, std::shared_ptr<class ClientConnection> conn);
    void handleLoginRequest(const chat::common::Message& msg, std::shared_ptr<class ClientConnection> conn);
    void handleRegisterRequest(const chat::common::Message& msg, std::shared_ptr<class ClientConnection> conn);
    void handleLogoutRequest(const chat::common::Message& msg, std::shared_ptr<class ClientConnection> conn);
    void handlePrivateMessage(const chat::common::Message& msg, std::shared_ptr<class ClientConnection> conn);
    void handleGroupMessage(const chat::common::Message& msg, std::shared_ptr<class ClientConnection> conn);
    void sendErrorResponse(std::shared_ptr<class ClientConnection> conn, const std::string& error_msg);
};

} // namespace gateway
} // namespace chat

#endif // CHAT_GATEWAY_GATEWAY_SERVICE_H

