#pragma once

#include <QDateTime>
#include <QString>

// Deletes a file if it isn't touched for a while.
// Used to delete dynamicSettings-editable.xml for VirtuAlert.

enum class EExpiringFileResult {
	DoNothing,
	DeleteFile,
};

struct ExpiringFile {
	ExpiringFile (const QString & filename, qint64 now);
	EExpiringFileResult decide (qint64 now, qint64 timeout);
	
	QString filename () const;
	
protected:
	QString fn;
	
	// This is technically a calendar time, but only because that's what
	// Qt returns. Hopefully, because the filesystem is internally storing
	// it as UTC, so it won't be affected by time zones or DST. Hopefully.
	
	// Within ExpiringFile I treat it as opaque, only checking it for
	// equality with previous QDateTimes.
	
	QDateTime last_mtime;
	qint64 last_change_monotonic;
};
