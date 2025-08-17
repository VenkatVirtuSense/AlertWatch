#pragma once

#include <string>

#include <QUdpSocket>

struct SelfPing {
	SelfPing ();
	
	int64_t get_most_recent_pong () const;
	
	void set_addrs (QHostAddress wifi, QHostAddress eth);
	void update (int64_t time);
	
private:
	QUdpSocket sock;
	uint16_t port;
	
	QHostAddress addr_wifi;
	QHostAddress addr_eth;
	
	std::string most_recent_nonce;
	int64_t next_interval;
	int64_t most_recent_pong;
	
	void send (QHostAddress addr);
};
