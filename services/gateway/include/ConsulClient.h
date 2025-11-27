#ifndef CHAT_GATEWAY_CONSUL_CLIENT_H
#define CHAT_GATEWAY_CONSUL_CLIENT_H

#include <string>
#include <vector>

namespace chat {
namespace gateway {

struct ServiceInstance {
    std::string service_id;
    std::string service_name;
    std::string address;
    int port;
    std::vector<std::string> tags;
    bool healthy;
    int64_t last_check;
};

class ConsulClient {
public:
    ConsulClient(const std::string& consul_host, int consul_port);
    ~ConsulClient();
    
    // 注册服务
    bool registerService(const std::string& service_name,
                        const std::string& service_id,
                        const std::string& host, int port,
                        const std::vector<std::string>& tags = {});
    
    // 注销服务
    bool deregisterService(const std::string& service_id);
    
    // 服务发现
    std::vector<ServiceInstance> discoverService(const std::string& service_name);
    
    // 健康检查
    bool checkServiceHealth(const std::string& service_id);
    
private:
    std::string consul_host_;
    int consul_port_;
    
    std::string buildUrl(const std::string& path);
    bool httpRequest(const std::string& method, const std::string& url, 
                    const std::string& body, std::string& response_body);
};

} // namespace gateway
} // namespace chat

#endif // CHAT_GATEWAY_CONSUL_CLIENT_H

