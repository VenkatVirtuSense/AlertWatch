#include <QCoreApplication>
#include <QDebug>
#include <QTimer>

#include "network-test/network-test.h"

int main (int argc, char ** argv) {
	QCoreApplication app (argc, argv);
	
	QTimer t;
	NetworkTest nt;
	
	QObject::connect (&t, SIGNAL (timeout ()), &nt, SLOT (tick ()));
	t.setInterval (2000);
	t.start ();
	
	nt.tick ();
	
	return app.exec ();
}
