#pragma once

#include <cstring> // for strlen
#include <curl/curl.h>

#include <iostream>
#include <string>
#include <chrono>
#include <fstream>
#include <deque>
#include <mutex>
#include <memory>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <functional>
#include "log.h"
#include "timer.h"
#include "singleton.h"

struct HttpReq {

  CURL* m_curl;
  CURLcode m_res;
  long m_httpcode = 0;

  std::string m_url;
  std::string m_content;
  std::string m_response;

  static size_t cb(void *data, size_t size, size_t nmemb, void *clientp)
  {
    size_t realsize = size * nmemb;
    std::string* str = (std::string*)clientp;
    *str += std::string((char*)data, size * nmemb);
  
    return realsize;
  }

public:

  virtual void send() {
    // SimpleLogger::Instance() << m_url + "::SEND::" + m_content << std::endl;
    m_res = curl_easy_perform(m_curl);
    if (m_res != CURLE_OK) {
    }
    // SimpleLogger::Instance() << m_url + "::REPLY::" + std::to_string(m_res) + "::" + std::to_string(m_httpcode) + "::" + m_response << std::endl;
    curl_easy_getinfo(m_curl, CURLINFO_RESPONSE_CODE, &m_httpcode);
  }

  HttpReq(const std::string& url, const std::string& content) : m_url(url), m_content(content) {
    m_curl = curl_easy_init();
    if (!m_curl){
      std::cerr << "curl_easy_init() failed" << std::endl;
      return ;
    }

    m_res = curl_easy_setopt(m_curl, CURLOPT_URL, m_url.c_str());
    if (m_res != CURLE_OK) {
      std::cerr << "set CURLOPT_URL failed: " << curl_easy_strerror(m_res) << std::endl;
    }
    m_res = curl_easy_setopt(m_curl, CURLOPT_PRIVATE, this);
    // m_res = curl_easy_setopt(m_curl, CURLOPT_VERBOSE, 1L);
    m_res = curl_easy_setopt(m_curl, CURLOPT_WRITEFUNCTION, cb);
    m_res = curl_easy_setopt(m_curl, CURLOPT_WRITEDATA, (void *)&m_response);
    m_res = curl_easy_setopt(m_curl, CURLOPT_TIMEOUT, 30L); // set maximum time (2s) the transfer is allowed to complete
  }

  virtual ~HttpReq() {
    curl_easy_cleanup(m_curl);
  }

  void getReturnCode () {
    curl_easy_getinfo(m_curl, CURLINFO_RESPONSE_CODE, &m_httpcode);
  }

  virtual void callback() {
    return;
  };

  virtual bool needRetry () {
		return false; // does not retry when fail to send a request by default
	}
};

class Heartbeat : public HttpReq {
  
  struct curl_slist *m_list = nullptr;
  std::function<void(const std::string&, CURLcode rc, long http_code, const std::string& ip, const double& download_bitrate, const double& upload_bitrate)> m_callback;

public:

  Heartbeat(const std::string& url, const std::string& content, const std::vector<std::string>& headers) : HttpReq(url, content) {
    for (const auto& header : headers) {
      m_list = curl_slist_append(m_list, header.c_str());
    }
    curl_easy_setopt(m_curl, CURLOPT_HTTPHEADER, m_list);
    curl_easy_setopt(m_curl, CURLOPT_POST, 1L);
    curl_easy_setopt(m_curl, CURLOPT_POSTFIELDSIZE, m_content.size());
    curl_easy_setopt(m_curl, CURLOPT_COPYPOSTFIELDS, m_content.c_str());
		curl_easy_setopt(m_curl, CURLOPT_CAINFO, "installed-version/Alert/cacert.pem");
		curl_easy_setopt(m_curl, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
  }

  void setCallback(std::function<void(const std::string&, CURLcode rc, long http_code, const std::string& ip, const double& download_bitrate, const double& upload_bitrate)> callback) {
    m_callback = callback;
  }

  void callback() override {
    //unit is byte/s
    double dl_speed;
    curl_easy_getinfo(m_curl, CURLINFO_SPEED_DOWNLOAD, &dl_speed);
    double ul_speed;
    curl_easy_getinfo(m_curl, CURLINFO_SPEED_UPLOAD, &ul_speed);

    char *ip;
    curl_easy_getinfo(m_curl, CURLINFO_PRIMARY_IP, &ip);
    std::string ipstr("didn't get ip");
    if(ip)
      ipstr = ip;
    if(m_callback)
      m_callback(m_response, m_res, m_httpcode, ipstr, dl_speed, ul_speed);
  }
};

// Heartbeat to server following with a system reboot, will retry if the request fails
// This request sends directly use curl_easy, is NOT handling by HttpReqManager curl_multi
class HeartbeatReboot : public Heartbeat {

  struct curl_slist *m_list = nullptr;
  std::function<void(CURLcode rc, long http_code)> m_callback;
	const int m_max_retry = 10; // retry for 10 times
	const int m_delay_sec = 2; // retry every 2s

public:

  HeartbeatReboot(const std::string& url, const std::string& content, const std::vector<std::string>& headers) : Heartbeat(url, content, headers) {};

  void setCallback(std::function<void(CURLcode rc, long http_code)> callback) {
    m_callback = callback;
  }

  void callback() override {
    if(m_callback)
      m_callback(m_res, m_httpcode);
  }

  void send() override {
    for (int i = 0; i < m_max_retry; i++) {
        m_res = curl_easy_perform(m_curl);
        curl_easy_getinfo(m_curl, CURLINFO_RESPONSE_CODE, &m_httpcode);
        if (m_res == CURLE_OK && m_httpcode == 200) {
          break;
        }
        std::this_thread::sleep_for(std::chrono::seconds(m_delay_sec));
    }
    callback();
  }
};

class UpdateReq : public HttpReq {

  struct curl_slist *list = NULL;
  std::string m_passwd;
  std::function<void(const std::string& resp, CURLcode rc, long http_code)> m_callback;

public:

  UpdateReq(const std::string& url, const std::string& passwd) : 
    HttpReq(url, ""), m_passwd(passwd) {
    // curl_easy_setopt(m_curl, CURLOPT_POST, 1L);
    curl_easy_setopt(m_curl, CURLOPT_USERPWD, passwd.c_str());
  }

  void setCallback(std::function<void(const std::string&, CURLcode rc, long http_code)> callback) {
    m_callback = callback;
  }

  void callback() override {
    if(m_callback)
      m_callback(m_response, m_res, m_httpcode);
  }

};

class CfgReq : public HttpReq {

  std::string m_passwd;
  std::function<void(const std::string& resp, CURLcode rc, long http_code)> m_callback;

public:

  CfgReq(const std::string& url, const std::string& content, const std::string& passwd) : 
    HttpReq(url, content), m_passwd(passwd) {
    curl_easy_setopt(m_curl, CURLOPT_USERPWD, passwd.c_str());
    curl_easy_setopt(m_curl, CURLOPT_POSTFIELDSIZE, m_content.size());
    curl_easy_setopt(m_curl, CURLOPT_COPYPOSTFIELDS, m_content.c_str());
    curl_easy_setopt(m_curl, CURLOPT_CAINFO, "installed-version/AlertWatch/cacert.pem");
		curl_easy_setopt(m_curl, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
  }

  void setCallback(std::function<void(const std::string&, CURLcode rc, long http_code)> callback) {
    m_callback = callback;
  }

  void callback() override {

    if(m_callback)
      m_callback(m_response, m_res, m_httpcode);
  }
};

class DisplayHttpReq : public HttpReq {

  std::function<void(const std::string& resp, CURLcode rc, long http_code)> m_callback;

public:

  DisplayHttpReq(const std::string& url, const std::string& content) : 
    HttpReq(url, content) {

    // Set the Authorization header
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    curl_easy_setopt(m_curl, CURLOPT_HTTPHEADER, headers);

    // Set the POST method with the body content
    curl_easy_setopt(m_curl, CURLOPT_POST, 1L);
    curl_easy_setopt(m_curl, CURLOPT_POSTFIELDS, m_content.c_str());
    curl_easy_setopt (m_curl, CURLOPT_POSTFIELDSIZE, m_content.size ());

    // Force HTTP/1.1 to avoid HTTP/2 framing issues
    curl_easy_setopt(m_curl, CURLOPT_HTTP_VERSION, CURL_HTTP_VERSION_1_1);
  }

  void setCallback(std::function<void(const std::string&, CURLcode rc, long http_code)> callback) {
    m_callback = callback;
  }
  
  void send() override {
    HttpReq::send();
    if (m_callback) {
      m_callback(m_response, m_res, m_httpcode);
    }
  }
};

class HttpReqManager {

  std::deque<HttpReq*> m_requests;
  std::mutex m_mutex;
  std::condition_variable m_cv;
  std::thread m_thread;
  std::atomic<bool> m_running = true;

public:

  HttpReqManager() {
    m_thread = std::thread(&HttpReqManager::run, this);
  }

  ~HttpReqManager() {
    stop();
    m_thread.join();
  }

  void run() {
    CURLM *multi_handle = curl_multi_init();
    CURLMsg *msg; /* for picking up messages with the transfer status */

    while (m_running) {
      std::deque<HttpReq*> requests;
      {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this] { return !m_requests.empty() || !m_running; });
        if (!m_running) {
          return;
        }
        requests.swap(m_requests);
      }
      for (const auto& request : requests) {
        curl_multi_add_handle(multi_handle, request->m_curl);
      }
      int still_running = 1; /* keep number of running handles */
      while(still_running) {
        std::deque<HttpReq*> reqs;
        {
          std::unique_lock<std::mutex> lock(m_mutex);
          reqs.swap(m_requests);
        }
        for (const auto& request : reqs)
          curl_multi_add_handle(multi_handle, request->m_curl);

        CURLMcode mc = curl_multi_perform(multi_handle, &still_running);

        if(still_running)
          /* wait for activity, timeout or "nothing" */
          mc = curl_multi_poll(multi_handle, NULL, 0, 0, NULL);

        if(mc)
          break;

        int msgs_left = 0;
        while((msg = curl_multi_info_read(multi_handle, &msgs_left))) {
          HttpReq* request = nullptr;
          bool needDelete = true;
          if(msg->msg == CURLMSG_DONE) {
            curl_easy_getinfo(msg->easy_handle, CURLINFO_PRIVATE, &request);
            request->m_res = msg->data.result;
            request->getReturnCode();
            if (request->m_res != CURLE_OK) {
              SimpleLogger::Instance() << request->m_url + ":::" + request->m_content << std::endl;
              SimpleLogger::Instance() << std::to_string(request->m_res) + ":::" <<std::to_string(request->m_httpcode)+":::"+ request->m_response << std::endl;
            }
            if (request->m_res != CURLE_OK || request->m_httpcode != 200) {
							needDelete = !request->needRetry ();
						}
            request->callback();
          }
          curl_multi_remove_handle(multi_handle, msg->easy_handle);
          if (request && needDelete)
            delete request;
        }
      }
    }
    curl_multi_cleanup(multi_handle);
  }

  void addRequest(HttpReq* request) {
    std::unique_lock<std::mutex> lock(m_mutex);
    m_requests.push_back(request);
    m_cv.notify_one();
  }

  void stop() {
    std::unique_lock<std::mutex> lock(m_mutex);
    m_running = false;
    m_cv.notify_one();
  }
};

void sendHeartbeat(const std::string& url, const std::string& content, const std::vector<std::string>& headers,
    std::function<void(const std::string&, CURLcode rc, long http_code, const std::string& ip, const double& download_bitrate, const double& upload_bitrate)> callback);

void sendHeartbeatReboot(const std::string& url, const std::string& content, const std::vector<std::string>& headers,
    std::function<void(CURLcode rc, long http_code)> callback);

void sendUpdate(const std::string& url, const std::string& passwd,
    std::function<void(const std::string&, CURLcode rc, long http_code)> callback);

void sendCfg(const std::string& url, const std::string& content, const std::string& passwd,
    std::function<void(const std::string&, CURLcode rc, long http_code)> callback);

std::string sendDisplay(const std::string& url, const std::string& content);
