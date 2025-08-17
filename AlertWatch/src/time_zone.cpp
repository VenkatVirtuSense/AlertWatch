#include "time_zone.h"

#include <QProcess>

#include "logger.h"
#include "utils.h"

namespace VirtuSense::TimeZone {
	SetResult Setter::set (
		const Logger & logger,
		const QString & tz
	) {
		if (tz == last_time_zone_set) {
			return SetResult::DidNothing;
		}
		
		// Doesn't really work on Persee 1
		
		const auto rc = QProcess::execute ("timedatectl", QStringList {
			"set-timezone",
			tz,
		});
		
		// Don't repeat the same command. If it fails, it's likely to
		// keep failing.
		
		last_time_zone_set = tz;
		
		if (rc != 0) {
			failure_count += 1;
			logger.write_line ("HMLYJNVD timedatectl set-timezone returned error");
			return SetResult::Failed;
		}
		
		const auto actual_tz = QString::fromUtf8 (QByteArray::fromStdString (string_from_file ("/etc/timezone"))).trimmed ();
		
		if (actual_tz != tz) {
			failure_count += 1;
			logger.write_line ("PFXOCYUL timedatectl set-timezone failed silently");
			return SetResult::Failed;
		}
		
		failure_count = 0;
		logger.write_line ("CINXT6MU timedatectl set-timezone appeared to have succeeded");
		return SetResult::DidOurBest;
	}
}
