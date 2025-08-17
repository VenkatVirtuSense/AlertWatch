#include "http_request.h"

static HttpReqManager http_req_manager;

void sendHeartbeat(const std::string& url, const std::string& content, const std::vector<std::string>& headers,
    std::function<void(const std::string&, CURLcode rc, long http_code, const std::string& ip, const double& download_bitrate, const double& upload_bitrate)> callback) {
    Heartbeat* request = new Heartbeat(url, content, headers);
    request->setCallback(callback);
    http_req_manager.addRequest(request);
}

void sendHeartbeatReboot(const std::string& url, const std::string& content, const std::vector<std::string>& headers,
    std::function<void(CURLcode rc, long http_code)> callback) {
    HeartbeatReboot request = HeartbeatReboot(url, content, headers);
    request.setCallback(callback);
    request.send();
}

void sendUpdate(const std::string& url, const std::string& passwd,
    std::function<void(const std::string&, CURLcode rc, long http_code)> callback) {
    UpdateReq* request = new UpdateReq(url, passwd);
    request->setCallback(callback);
    http_req_manager.addRequest(request);
}

void sendCfg(const std::string& url, const std::string& content, const std::string& passwd,
    std::function<void(const std::string&, CURLcode rc, long http_code)> callback) {
    CfgReq* request = new CfgReq(url, content, passwd);
    request->setCallback(callback);
    http_req_manager.addRequest(request);
}

std::string sendDisplay(const std::string& url, const std::string& content) {
    std::string response;
    bool response_ready = false;

    DisplayHttpReq request =  DisplayHttpReq(url, content);
    request.setCallback([&](const std::string& resp, CURLcode rc, long http_code) {
        {
        response = resp;
        response_ready = true;
        }
    });
    request.send();

    return response;
}
