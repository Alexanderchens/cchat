#include "ConsulClient.h"
#include "Logger.h"
#include <sstream>
#include <curl/curl.h>

namespace chat {
namespace gateway {

ConsulClient::ConsulClient(const std::string& consul_host, int consul_port)
    : consul_host_(consul_host)
    , consul_port_(consul_port) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

ConsulClient::~ConsulClient() {
    curl_global_cleanup();
}

std::string ConsulClient::buildUrl(const std::string& path) {
    std::ostringstream oss;
    oss << "http://" << consul_host_ << ":" << consul_port_ << path;
    return oss.str();
}

bool ConsulClient::httpRequest(const std::string& method, const std::string& url,
                               const std::string& body) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return false;
    }
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
    
    if (!body.empty()) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    }
    
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    
    return res == CURLE_OK;
}

bool ConsulClient::registerService(const std::string& service_name,
                                   const std::string& service_id,
                                   const std::string& host, int port,
                                   const std::vector<std::string>& tags) {
    // TODO: 实现Consul服务注册
    LOG_INFO("Registering service: " + service_name + " (" + service_id + ")");
    return true;
}

bool ConsulClient::deregisterService(const std::string& service_id) {
    // TODO: 实现Consul服务注销
    LOG_INFO("Deregistering service: " + service_id);
    return true;
}

std::vector<ServiceInstance> ConsulClient::discoverService(const std::string& service_name) {
    // TODO: 实现Consul服务发现
    LOG_INFO("Discovering service: " + service_name);
    return {};
}

bool ConsulClient::checkServiceHealth(const std::string& service_id) {
    // TODO: 实现健康检查
    return true;
}

} // namespace gateway
} // namespace chat

