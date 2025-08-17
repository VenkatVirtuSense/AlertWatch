#pragma once

#include <QObject>

#include <QSocketNotifier>

class VitalWatch: public QObject {
Q_OBJECT
public:
	VitalWatch ();
	virtual ~VitalWatch ();
	
protected slots:
	void socket_ready_read ();
	
private:
	int sock;
	QSocketNotifier * sock_notifier;
};
