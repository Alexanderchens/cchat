#ifndef CHAT_GATEWAY_SERVER_SOCKET_H
#define CHAT_GATEWAY_SERVER_SOCKET_H

#include <string>
#include <memory>

namespace chat {
namespace gateway {

class ClientConnection;

class ServerSocket {
public:
    ServerSocket(int port);
    ~ServerSocket();
    
    bool start();
    void stop();
    std::shared_ptr<ClientConnection> acceptConnection();
    
    bool isRunning() const { return running_; }
    
private:
    int server_fd_;
    int port_;
    bool running_;
    
    bool createSocket();
    void closeSocket();
};

} // namespace gateway
} // namespace chat

#endif // CHAT_GATEWAY_SERVER_SOCKET_H

