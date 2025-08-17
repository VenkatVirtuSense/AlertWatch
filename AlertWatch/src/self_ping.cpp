#include "self_ping.h"

#include <iostream>

#include <QDebug>

#include "network.h"
#include "nonce.h"

using namespace std;

SelfPing::SelfPing ():
	port (5962),
	next_interval (0),
	most_recent_pong (0)
{
	// Random port above 1024, hopefully not used by anything else
	sock.bind (5962);
}

int64_t SelfPing::get_most_recent_pong () const {
	return most_recent_pong;
}

void SelfPing::set_addrs (const QHostAddress wifi, const QHostAddress eth) 
{
	// qDebug () << wifi << wifi.toIPv4Address ();
	// qDebug () << eth << eth.toIPv4Address ();
	addr_wifi = wifi;
	addr_eth = eth;
}

void SelfPing::send (QHostAddress addr) {
	if (addr.isNull ()) {
		// cout << "Null address" << endl;
		return;
	}
	
	if (Network::isLinkLocal (addr)) {
		// cout << "Link-local address" << endl;
		return;
	}
	
	sock.writeDatagram (QByteArray::fromStdString (most_recent_nonce), addr, port);
	// cout << "Sent self-ping" << endl;
}

void SelfPing::update (const int64_t time)
{
	const size_t nonce_length = 16;
	
	if (time >= next_interval) {
		most_recent_nonce = get_random_binary (nonce_length);
		
		send (addr_wifi);
		send (addr_eth);
		
		while (time >= next_interval) {
			next_interval += 30000;
		}
	}
	
	while (sock.hasPendingDatagrams ()) {
		string buffer;
		buffer.resize (sock.pendingDatagramSize ());
		sock.readDatagram (buffer.data (), buffer.size ());
		
		if (most_recent_nonce.size () != nonce_length) {
			// Haven't sent any pings yet, this can't possibly match.
			continue;
		}
		
		if (buffer == most_recent_nonce) {
			// cout << "Got self-pong" << endl;
			most_recent_pong = time;
		}
		else {
			cout << "Got some other weird spam" << endl;
		}
	}
}
