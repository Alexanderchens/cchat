#ifndef CHAT_MESSAGE_CONSUL_CLIENT_H
#define CHAT_MESSAGE_CONSUL_CLIENT_H

#include <string>

namespace chat {
namespace message {

class ConsulClient {
public:
    ConsulClient(const std::string& consul_host, int consul_port);
    ~ConsulClient();
    
    bool registerService(const std::string& service_name,
                        const std::string& service_id,
                        const std::string& host, int port);
    
private:
    std::string consul_host_;
    int consul_port_;
};

} // namespace message
} // namespace chat

#endif // CHAT_MESSAGE_CONSUL_CLIENT_H

