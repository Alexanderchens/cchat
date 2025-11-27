#ifndef CHAT_MESSAGE_CONSUL_CLIENT_H
#define CHAT_MESSAGE_CONSUL_CLIENT_H

#include <string>
#include <vector>

namespace chat {
namespace message {

class ConsulClient {
public:
    ConsulClient(const std::string& consul_host, int consul_port);
    ~ConsulClient();
    
    bool registerService(const std::string& service_name,
                        const std::string& service_id,
                        const std::string& host, int port,
                        const std::vector<std::string>& tags = {});
    
private:
    std::string consul_host_;
    int consul_port_;
    
    std::string buildUrl(const std::string& path);
    bool httpRequest(const std::string& method, const std::string& url, 
                    const std::string& body, std::string& response_body);
};

} // namespace message
} // namespace chat

#endif // CHAT_MESSAGE_CONSUL_CLIENT_H

