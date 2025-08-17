#include "test_curl.h"

#include <iostream>

#include "CurlEasy.h"

namespace VirtuSense::Subcommands {
	using namespace std;
	
	size_t null_write_callback (char * ptr, size_t size, size_t nmemb, void * userdata) {
		return size * nmemb;
	}
	
	int test_curl () {
		{
			auto curl = curl_easy_init ();
			
			curl_easy_setopt (curl, CURLOPT_URL, "https://example.com");
			curl_easy_setopt (curl, CURLOPT_CERTINFO, 1L);
			curl_easy_setopt (curl, CURLOPT_WRITEFUNCTION, null_write_callback);
			
			auto res = curl_easy_perform (curl);
			
			if (res != 0) {
				cerr << "44WDUETT Failed to contact server, even without mitmproxy" << endl;
			}
			else {
				struct curl_certinfo * ci = nullptr;
				res = curl_easy_getinfo (curl, CURLINFO_CERTINFO, &ci);
				
				if (res == 0) {
					cout << ci->num_of_certs << " certs." << endl;
					
					for (uint32_t i = 0; i < ci->num_of_certs; i += 1) {
						struct curl_slist * slist = nullptr;
						
						for (slist = ci->certinfo [i]; slist != nullptr; slist = slist->next) {
							cout << slist->data << endl;
						}
					}
				}
			}
			
			curl_easy_cleanup (curl);
		}
		
		{
			auto curl = curl_easy_init ();
			
			curl_easy_setopt (curl, CURLOPT_URL, "https://example.com");
			curl_easy_setopt (curl, CURLOPT_CERTINFO, 1L);
			curl_easy_setopt (curl, CURLOPT_WRITEFUNCTION, null_write_callback);
			
			// Use localhost mitmproxy
			
			curl_easy_setopt (curl, CURLOPT_PROXY, "http://127.0.0.1:8080");
			
			auto res = curl_easy_perform (curl);
			
			if (res != 0) {
				cerr << "BRAGGB7J Failed to use mitmproxy" << endl;
				return 1;
			}
			else {
				struct curl_certinfo * ci = nullptr;
				res = curl_easy_getinfo (curl, CURLINFO_CERTINFO, &ci);
				
				if (res == 0) {
					cout << ci->num_of_certs << " certs." << endl;
					
					for (uint32_t i = 0; i < ci->num_of_certs; i += 1) {
						struct curl_slist * slist = nullptr;
						
						for (slist = ci->certinfo [i]; slist != nullptr; slist = slist->next) {
							cout << slist->data << endl;
						}
					}
				}
			}
			
			curl_easy_cleanup (curl);
		}
		
		return 0;
	}
}
