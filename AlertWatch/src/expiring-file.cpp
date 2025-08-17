#include "expiring-file.h"

#include <QDebug>
#include <QFileInfo>

QDateTime lastModified (QString fn) {
	return QFileInfo (fn).lastModified ();
}

ExpiringFile::ExpiringFile (
	const QString & filename, 
	qint64 now
):
	fn (filename),
	last_mtime (lastModified (fn)),
	last_change_monotonic (now)
{
	//
}

EExpiringFileResult ExpiringFile::decide (qint64 now, qint64 timeout)
{
	const auto new_mtime = lastModified (fn);
	constexpr bool debug = false;
	
	if (new_mtime == last_mtime) {
		if (now - last_change_monotonic >= timeout) {
			return EExpiringFileResult::DeleteFile;
		}
		
		if (debug) {
			qDebug() << "File hasn't changed but hasn't expired";
		}
	}
	else {
		// Reset the internal timer but take no action
		
		last_change_monotonic = now;
		last_mtime = new_mtime;
		
		if (debug) {
			qDebug() << "File changed";
		}
	}
	
	return EExpiringFileResult::DoNothing;
}

QString ExpiringFile::filename () const {
	return fn;
}
