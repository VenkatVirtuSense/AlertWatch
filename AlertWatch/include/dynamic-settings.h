#pragma once

#include <optional>

#include <QString>
#include <QVector>

#include "key-value-pair.h"

struct DynamicSettings {
	// Required
	QString Risk;
	QString ViolentType;
	
	// Optional
	QString RoomNo;
	std::optional <QString> Volume;
	std::optional <QString> Language;
	bool run_video_loopback;
    bool using_websocket;
	bool enable_monitoring;

	QVector <KeyValuePair> Opaque;
	
	DynamicSettings ();
	
	QString to_string () const;
};
