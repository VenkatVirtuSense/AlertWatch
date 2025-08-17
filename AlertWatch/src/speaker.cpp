#include "speaker.h"

#include <stdint.h>
#include <string>

#include <QProcess>
#include <QRegularExpression>
#include <QTextStream>
#include <QString>
#include <QCoreApplication>  // Include the QCoreApplication header

#include "io-thread.h"
#include "logger.h"
#include "utils.h"
#include <iostream>

namespace VirtuSense::Speaker {
    using namespace std;

    struct Setup {
		IoThread & io_thread;
		const DayLogger & logger;
		
		EError exec ();
		
	private:
		void log (const string & line) {
			logger.line (io_thread, line);
		}

	};

    EError Setup::exec () {
		int rc = 0;

		QProcess process;
		process.start("pacmd", QStringList() << "list-sinks");
		process.waitForFinished();
		
		QString output = process.readAllStandardOutput();

		QRegularExpression sinkRegex(R"(name:\s*<(.*?)>)");
		QRegularExpressionMatchIterator i = sinkRegex.globalMatch(output);
		
		while (i.hasNext()) {
			QRegularExpressionMatch match = i.next();
			QString sinkName = match.captured(1);

			rc = QProcess::execute("pacmd", QStringList {
				"set-sink-mute",
				sinkName,
				QString::number(0)
			});

			if (rc != 0) {
				log("Error S3TS1NK: pacmd set-sink-mute failed for sink: " + sinkName.toStdString());
				return EError::SetSinkMuteFail;
			}
		}

		return EError::Ok;
	}

    EError setup (
		IoThread & io_thread, 
		const DayLogger & logger
	) {
		Setup s {
			io_thread,
			logger
		};
		
		return s.exec ();
	}
}