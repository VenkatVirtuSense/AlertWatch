#include "vital-watch.h"

#include <string.h>
#include <string>

#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#include <QDebug>

using namespace std;

VitalWatch::VitalWatch (): QObject () {
	string filename ("uds_socket");
	
	sockaddr_un addr;
	addr.sun_family = AF_UNIX;
	const size_t UNIX_PATH_MAX = 108;
	
	memset (addr.sun_path, 0, UNIX_PATH_MAX);
	memcpy (addr.sun_path, filename.c_str (), min (UNIX_PATH_MAX, filename.size ()));
	
	sock = socket (AF_UNIX, SOCK_SEQPACKET, 0);
	bind (sock, (const sockaddr *)&addr, sizeof (addr));
	
	sock_notifier = new QSocketNotifier (sock, QSocketNotifier::Read, this);
	connect (sock_notifier, SIGNAL (activated (int)), this, SLOT (socket_ready_read ()));
}

VitalWatch::~VitalWatch () = default;

void VitalWatch::socket_ready_read () {
	qDebug() << "Socket ready read";
	char b;
	
	read (sock, &b, 1);
}
