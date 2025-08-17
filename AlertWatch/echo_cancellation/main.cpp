#include <iostream>
#include <stdint.h>

#include <QDebug>
#include <QProcess>
#include <QString>
#include <QThread>

using namespace std;

struct PulseStatus {
	QString kinect_source_name;
	bool kinect_cancelled = false;
	bool cancelled_volume_is_good = false;
};

PulseStatus get_pulse_status (uint32_t expected_volume) {
	QProcess p;
	p.start ("pacmd", QStringList {
		"list-sources",
	});
	p.waitForFinished ();
	
	PulseStatus output;
	
	QString line;
	QString current_name;
	
	while (p.canReadLine ()) {
		line = p.readLine ();
		
		if (line.startsWith ("\tname:")) {
			current_name = line.mid (8, line.size () - 8 - 2);
			if (line.startsWith ("\tname: <alsa_input.usb-Microsoft_Corporation._Azure_Kinect_Microphone_Array_")) {
				output.kinect_source_name = line.mid (8, line.size () - 8 - 2);
			}
			if (line.startsWith ("\tname: <CancelledKinect")) {
				output.kinect_cancelled = true;
			}
		}
		
		if (current_name == "CancelledKinect" && line.startsWith ("\tvolume: ")) {
			const auto volume = line.mid (9);
			qDebug () << volume;
			if (volume.startsWith ("mono: " + QString::number (expected_volume))) {
				output.cancelled_volume_is_good = true;
			}
		}
	}
	
	return output;
}
int set_cancelled_volume (uint32_t expected_volume) {
	int rc = 0;
	uint32_t good_samples = 0;
	
	for (uint32_t i = 0; i < 10; i++) {
		const auto status = get_pulse_status (expected_volume);
		if (status.cancelled_volume_is_good) {
			cerr << "CancelledKinect volume appears correct." << endl;
			good_samples += 1;
			if (good_samples >= 3) {
				return 0;
			}
		}
		else {
			cerr << "Trying to fix CancelledKinect volume..." << endl;
			good_samples = 0;
		}
		
		rc = QProcess::execute ("pacmd", QStringList {
			"set-source-volume",
			"CancelledKinect",
			QString::number (expected_volume),
		});
		if (rc != 0) {
			return rc;
		}
	}
	
	cerr << "Couldn't fix CancelledKinect volume." << endl;
	return 1;
}

int echo_cancel_kinect (const QString & kinect_source_name) {
	int rc = 0;
	rc = QProcess::execute ("pacmd", QStringList {
		"load-module",
		"module-echo-cancel",
		"source_properties=\"device.description=CancelledKinect\"",
		"source_name=\"CancelledKinect\"",
		"source_master=\"" + kinect_source_name + "\"",
	});
	if (rc != 0) {
		return rc;
	}
	
	rc = QProcess::execute ("pacmd", QStringList {
		"set-default-source",
		"CancelledKinect",
	});
	if (rc != 0) {
		return rc;
	}
	
	return 0;
}

int main () {
	const uint32_t expected_volume = 131072;
	
	const auto status = get_pulse_status (expected_volume);
	
	if (! status.kinect_cancelled) {
		if (status.kinect_source_name.isEmpty ()) {
			cerr << "State = Kinect disconnected" << endl;
			return 1;
		}
		else {
			cerr << "State = Kinect not cancelled" << endl;
			// cout << status.kinect_source_name.toUtf8 ().toStdString () << endl;
			auto rc = echo_cancel_kinect (status.kinect_source_name);
			if (rc != 0) {
				cerr << "Error cancelling Kinect" << endl;
				return 1;
			}
			
			rc = set_cancelled_volume (expected_volume);
			if (rc != 0) {
				cerr << "Error setting volume" << endl;
				return 1;
			}
			
			return 0;
		}
	}
	else {
		if (! status.cancelled_volume_is_good) {
			cerr << "State = Kinect wrong volume" << endl;
			auto rc = set_cancelled_volume (expected_volume);
			if (rc != 0) {
				cerr << "Error setting volume" << endl;
				return 1;
			}
			
			return 0;
		}
		else if (status.kinect_source_name.isEmpty ()) {
			cerr << "State = Invalid" << endl;
			return 1;
		}
		else {
			cerr << "State = Kinect echo-cancelled" << endl;
			return 0;
		}
	}
	
	cerr << "Impossible program state" << endl;
	return 1;
}
