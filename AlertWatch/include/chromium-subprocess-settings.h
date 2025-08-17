#pragma once

#include <QProcess>
#include <QString>

namespace ChromiumSubprocess {

struct Settings {
	QString data_dir = "/home/vst/snap/chromium/common/chromium-vst";
	QString idle_url = "about:blank";
	
	int32_t start_delay_ms = 15000;
	int32_t stop_delay_ms = 15000;
	int32_t idle_delay_ms = 4000;
	
	bool enable_fix_alsa;
	bool show_chromium_debug = true;
	bool disable_fullscreen_chromium = false;

	Settings() {
		const auto rc = QProcess::execute("cp", QStringList{"/home/vst/VirtuSense/VirtuAlert/installed-version/AlertWatch/vst-chromium-default-page.html", "/home/vst/vst-chromium-default-page.html"});
		idle_url = (rc == 0) ? "/home/vst/vst-chromium-default-page.html" : "about:blank";
	};
};

}
