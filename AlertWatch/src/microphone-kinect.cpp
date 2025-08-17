#include "microphone.h"

#include <stdint.h>
#include <string>

#include <QProcess>
#include <QString>
#include <QCoreApplication>  // Include the QCoreApplication header

#include "io-thread.h"
#include "logger.h"
#include "utils.h"
#include <iostream>

namespace VirtuSense::Microphone {
	using namespace std;
	
	struct PulseStatus {
		QString kinect_source_name;
		bool kinect_canceled = false;
		bool cancelled_volume_is_good = false;
	};
	
	struct Setup {
		IoThread & io_thread;
		const DayLogger & logger;
		const Settings & settings;
		
		EError exec ();
		
	private:
		void log (const string & line) {
			logger.line (io_thread, line);
		}
		
		PulseStatus get_pulse_status ();
		EError set_canceled_volume ();
		int unmute_michrophone ();
		EError echo_cancel_kinect (const QString &);
		int cancel_kinect_set_default ();
	};

	PulseStatus Setup::get_pulse_status () {
		Timer timer;

		// Create a flag to track whether we've fetched the pulse status
		bool pulseStatusFetched = false;
		PulseStatus output;

		timer.start([&]() {
			QProcess p_pacmd;
			p_pacmd.start("pacmd", QStringList {
				"list-sources",
			});
			p_pacmd.waitForFinished();
			QString line;
			QString current_name;
			while (p_pacmd.canReadLine()) {
				line = p_pacmd.readLine ();
				if (line.startsWith ("\tname:")) {
					current_name = line.mid (8, line.size () - 8 - 2);
					if (line.startsWith ("\tname: <alsa_input.usb-Microsoft_Corporation._Azure_Kinect_Microphone_Array_")) {
						output.kinect_source_name = line.mid (8, line.size () - 8 - 2);
					}
					if (line.startsWith ("\tname: <CancelledKinect")) {
						output.kinect_canceled = true;
					}
				}
				if (current_name == "CancelledKinect" && line.startsWith ("\tvolume: ")) {
					const auto volume = line.mid (9);
					if (volume.startsWith ("mono: " + QString::number (settings.expected_volume))) {
						output.cancelled_volume_is_good = true;
					}
				}
            }
            pulseStatusFetched = true;
		}, 100); // Delay of 100 milliseconds

        // Wait for the timer to complete the delay
        while (!pulseStatusFetched) {
			// cout << "Waiting for timer..." << endl;
            QCoreApplication::processEvents(); // keep processing other AW events while the delay is not finished
        }

		return output;
	}
	
	EError Setup::set_canceled_volume () {
		int rc = 0;
		uint32_t good_samples = 0;

		for (uint32_t i = 0; i < 10; i++) {
			const auto status = get_pulse_status ();
			if (status.cancelled_volume_is_good) {
				log ("Info  CP2XH2PP: CancelledKinect volume appears correct.");
				good_samples += 1;
				if (good_samples >= 3) {
					return EError::Ok;
				}
			}
			else {
				// cerr << "Trying to fix CancelledKinect volume..." << endl;
				good_samples = 0;
			}

			rc = QProcess::execute ("pacmd", QStringList {
				"set-source-volume",
				"CancelledKinect",
				QString::number (settings.expected_volume),
			});
			if (rc != 0) {
				log ("Error BINYOXBC: pacmd set-source-volume failed");
				return EError::VolumeNotSet2;
			}
			if (unmute_michrophone() != 0) {
				log ("Error NY31SDF3: pacmd set-source-mute failed");
				return EError::DefaultUnmuteNotSet;
			}
		}
		
		log ("Error 4MIOVPD2: Couldn't fix CancelledKinect volume.");
		return EError::VolumeNotSet1;
	}
	
	EError Setup::echo_cancel_kinect (const QString & kinect_source_name) {
		int rc = 0;
		rc = QProcess::execute ("pacmd", QStringList {
			"load-module",
			"module-echo-cancel",
			"source_properties=\"device.description=CancelledKinect\"",
			"source_name=\"CancelledKinect\"",
			"source_master=\"" + kinect_source_name + "\"",
		});
		if (rc != 0) {
			log ("Error 6QW36T3Y: pacmd load-module failed");
			return EError::EchoNotCanceled;
		}
		
		rc = cancel_kinect_set_default();
		if (rc != 0) {
			log ("Error 2A7RB6VM: pacmd set-default-source failed");
			return EError::DefaultSourceNotSet;
		}
		
		return EError::Ok;
	}

	int Setup::unmute_michrophone () {
		int rc = 0;
		rc = QProcess::execute ("pacmd", QStringList {
			"set-source-mute",
			"CancelledKinect",
			QString::number (0),
		});
		return rc;
	}


	int Setup::cancel_kinect_set_default () {
		int rc_d = 0;
		rc_d = QProcess::execute ("pacmd", QStringList {
			"set-default-source",
			"CancelledKinect",
		});
	
		return rc_d;
	}
	
	EError Setup::exec () {
		
		const auto status = get_pulse_status ();
		if (! status.kinect_canceled) {
			if (status.kinect_source_name.isEmpty ()) {
				log ("Error 7YVXMVPO: State = Kinect disconnected");
				return EError::MicrophoneNotConnected;
			}
			else {
				log ("Info  AEEPCXKE: State = Kinect not cancelled");
				// cout << status.kinect_source_name.toUtf8 ().toStdString () << endl;
				
				if (auto rc = echo_cancel_kinect (status.kinect_source_name);
					rc != EError::Ok) {
					log ("Error cancelling Kinect");
					return rc;
				}
				
				if (const auto rc = set_canceled_volume ();
					rc != EError::Ok) {
					log ("Error setting volume");
					return rc;
				}
				
				return EError::Ok;
		}
		}
		else {
			if (unmute_michrophone() != 0) {
				log ("Error NY31SDF3: pacmd set-source-mute failed");
				return EError::DefaultUnmuteNotSet;
			}
			
			if (const auto rc = cancel_kinect_set_default(); rc != 0) {
				log ("Error 2A7RB6VM: pacmd set-default-source failed");
				return EError::DefaultSourceNotSet;
			}

			if (! status.cancelled_volume_is_good) {
				log ("Info  FZVWQ232: State = Kinect wrong volume");
				if (auto rc = set_canceled_volume();
					rc != EError::Ok)
				{
					log ("Error setting volume");
					return rc;
				}

				return EError::Ok;
			}
			else if (status.kinect_source_name.isEmpty ()) {
				log ("Error UKYJBEAN: State = Invalid");
				return EError::ImpossibleState;
			}
			else {
				log ("Info  HRCCFV5A: State = Kinect echo-cancelled");
				return EError::Ok;
			}
		}
		log ("Error UKYJBEAN: Impossible program state");
		return EError::ImpossibleState;
	}
	
	EError setup (
		IoThread & io_thread, 
		const DayLogger & logger, 
		const Settings & settings
	) {
		Setup s {
			io_thread,
			logger,
			settings,
		};
		
		return s.exec ();
	}
}
