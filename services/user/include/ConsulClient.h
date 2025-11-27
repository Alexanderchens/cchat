#ifndef CHAT_USER_CONSUL_CLIENT_H
#define CHAT_USER_CONSUL_CLIENT_H

#include <string>
#include <vector>

namespace chat {
namespace user {

class ConsulClient {
public:
    ConsulClient(const std::string& host = "localhost", int port = 8500);
    ~ConsulClient();
    
    bool registerService(const std::string& service_name,
                       const std::string& service_id,
                       const std::string& address,
                       int port,
                       const std::vector<std::string>& tags = {});
    
    bool deregisterService(const std::string& service_id);
    
    std::vector<std::string> discoverService(const std::string& service_name);
    
private:
    std::string host_;
    int port_;
    std::string base_url_;
    
    std::string buildUrl(const std::string& path);
    bool httpRequest(const std::string& method, const std::string& url, 
                    const std::string& body, std::string& response_body);
};

} // namespace user
} // namespace chat

#endif // CHAT_USER_CONSUL_CLIENT_H

