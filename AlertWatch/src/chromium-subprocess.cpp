#include "chromium-subprocess.h"

#include <iostream>
#include <utility>
#include <vector>

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QProcess>

#include "Tracy.hpp"

#include "chromium-subprocess-settings.h"
#include "platform.h"

namespace ChromiumSubprocess {

using namespace std;

struct ProcessDecision {
	bool terminate = false;
	bool start = false;
	bool clear_files = true;
	string start_url;
	
	bool operator == (const ProcessDecision & x) const {
		if (terminate != x.terminate) {
			return false;
		}
		if (start != x.start) {
			return false;
		}
		if (start_url != x.start_url) {
			return false;
		}
		
		return true;
	}
	
	bool operator != (const ProcessDecision & x) const {
		// C++ nonsense
		return ! (*this == x);
	}
	
	string to_desc (string name) const {
		if (start) {
			return name + ": start";
		}
		else if (terminate) {
			return name + ": terminate";
		}
		else {
			return "";
		}
	}
	
	static ProcessDecision make_terminate () {
		ProcessDecision x;
		x.terminate = true;
		return x;
	}
	
	static ProcessDecision make_start (string url) {
		ProcessDecision x;
		x.start = true;
		x.start_url = url;
		return x;
	}
	
	static ProcessDecision make_ipc_start (string url) {
		ProcessDecision x;
		x.start = true;
		x.clear_files = false;
		x.start_url = url;
		return x;
	}
};

struct DecisionState {
	string last_launched_url;
	string last_input_url;
	int64_t last_cmd_start_ms = 0;
	int64_t last_cmd_stop_ms = 0;
	int64_t last_idle_launch_ms = 0;
	
	string to_desc () const {
		return "`" + last_launched_url + "`, `" + last_input_url + "`, `" + std::to_string (last_cmd_start_ms) + "`, `" + std::to_string (last_cmd_stop_ms) + "`";
	}
};

struct Controller::Impl {
	const Settings & settings;
	IoThread & io;
	const DayLogger & logger;
	
	QProcess chromium_a;
	QProcess chromium_b;
	string current_url;
	DecisionState decision_state;
	
	Impl (const Settings &, IoThread &, const DayLogger &);
	
	bool subprocess_is_running () const;
	
	void set_url (const string & url, int64_t now_ms);
	string get_url () const;
	
	void update (int64_t now_ms);
	
private:
	void manage_chromium (QProcess & chromium, const ProcessDecision & d);
	void start_chromium (QProcess & chromium, const string & url, bool clear_files);
};

Controller::Impl::Impl (const Settings & s, IoThread & io, const DayLogger & l):
	settings (s),
	io (io),
	logger (l),
	chromium_a (),
	chromium_b ()
{
	// Link asoundrc into place so ALSA will make the dmix device
	
	if (settings.enable_fix_alsa) {
		if (QFile::link ("/home/ubuntu/VirtuSense/VirtuAlert/installed-version/AlertWatch/asoundrc", "/home/ubuntu/.asoundrc"))
		{
			qDebug() << "Linked asoundrc. Run `sudo alsa reload` or reboot if sound doesn't work.";
		}
	}
}

bool Controller::Impl::subprocess_is_running () const 
{
	return decision_state.last_launched_url != "";
}

void Controller::Impl::set_url (
	const string & url,
	int64_t now_ms
)
{
	current_url = url;
	update (now_ms);
}

string Controller::Impl::get_url () const {
	return current_url;
}

struct DecisionInput {
	DecisionState state;
	
	string current_url = "";
	int64_t now_ms = 0;
	bool chromium_a_is_running = false;
	
	// Only used for the "cache warmer" feature
	bool chromium_b_is_running = false;
	
	string to_desc () const {
		string s;
		
		if (current_url.empty ()) {
			s = "Server: Off";
		}
		else {
			s = "Server: Call";
		}
		
		if (chromium_a_is_running && chromium_b_is_running) {
			s += ", AB on";
		}
		else if (chromium_a_is_running) {
			s += ", A on";
		}
		else if (chromium_b_is_running) {
			s += ", B on";
		}
		else {
			s += ", all off";
		}
		
		return s;
	}
};

struct DecisionOutput {
	DecisionState state;
	
	ProcessDecision chromium_a;
	ProcessDecision chromium_b;
	
	string to_desc () const {
		return chromium_a.to_desc ("A") + ", " + chromium_b.to_desc ("B");
	}
};

DecisionOutput decide_3 (const Settings & settings, const DecisionInput & input)
{
	ProcessDecision chr_a;
	ProcessDecision chr_b;
	auto state = input.state;
	state.last_launched_url = input.current_url;
	
	if (input.current_url == "") {
		if (input.state.last_launched_url == "") {
			if (! input.chromium_a_is_running) {
				chr_a = ProcessDecision::make_start (settings.idle_url.toUtf8 ().toStdString ());
			}
		}
		else {
			if (input.chromium_a_is_running) {
				chr_a = ProcessDecision::make_terminate ();
			}
		}
		
		if (input.chromium_b_is_running) {
			chr_b = ProcessDecision::make_terminate ();
		}
	}
	else {
		if (input.state.last_launched_url == "") {
			chr_b = ProcessDecision::make_ipc_start (input.current_url);
		}
		else {
			
		}
	}
	
	return DecisionOutput {
		state,
		chr_a,
		chr_b,
	};
}

DecisionOutput decide_4 (const Settings & settings, const DecisionInput & input)
{
	ProcessDecision chr_a;
	ProcessDecision chr_b;
	auto state = input.state;
	
	if (
		input.current_url.empty () && 
		! input.state.last_input_url.empty ()
	) {
		state.last_cmd_stop_ms = input.now_ms;
	}
	else if (
		! input.current_url.empty () &&
		input.state.last_input_url.empty ()
	) {
		state.last_cmd_start_ms = input.now_ms;
	}
	
	if (
		input.chromium_a_is_running == true &&
		input.chromium_b_is_running == false &&
		! input.current_url.empty () &&
		input.now_ms >= state.last_cmd_start_ms + settings.start_delay_ms &&
		state.last_launched_url.empty () &&
		input.now_ms >= state.last_idle_launch_ms + settings.idle_delay_ms
	) {
		// Start the call after a delay
		chr_b = ProcessDecision::make_ipc_start (input.current_url);
		state.last_launched_url = input.current_url;
	}
	else if (
		input.current_url.empty () &&
		input.now_ms >= state.last_cmd_stop_ms + settings.stop_delay_ms &&
		! state.last_launched_url.empty ()
	) {
		// Stop the call after a delay
		chr_a = ProcessDecision::make_terminate ();
		chr_b = ProcessDecision::make_terminate ();
		state.last_launched_url = "";
	}
	else if (
		! input.current_url.empty () &&
		! state.last_launched_url.empty () &&
		input.current_url != state.last_launched_url
	) {
		// Stop the call when changing URLs
		chr_a = ProcessDecision::make_terminate ();
		chr_b = ProcessDecision::make_terminate ();
		state.last_launched_url = "";
	}
	else if (
		input.chromium_a_is_running == false &&
		input.chromium_b_is_running == false
	) {
		// Open the idle URL between calls
		chr_a = ProcessDecision::make_start (settings.idle_url.toUtf8 ().toStdString ());
		state.last_launched_url = "";
		state.last_idle_launch_ms = input.now_ms;
	}
	
	state.last_input_url = input.current_url;
	
	return DecisionOutput {
		state,
		chr_a,
		chr_b,
	};
}

void Controller::Impl::update (int64_t now_ms) {
	const DecisionInput input {
		decision_state,
		current_url,
		now_ms,
		chromium_a.state () != QProcess::NotRunning,
		chromium_b.state () != QProcess::NotRunning,
	};
	
	const auto decision = decide_4 (settings, input);
	
	if (settings.show_chromium_debug) {
		const auto debug_string = "Chromium: " + input.to_desc () + " --> " + decision.to_desc ();
		logger.line (io, debug_string);
	}
	
	manage_chromium (chromium_a, decision.chromium_a);
	manage_chromium (chromium_b, decision.chromium_b);
	
	decision_state = decision.state;
}

void Controller::Impl::manage_chromium (QProcess & chromium, const ProcessDecision & d) {
	if (d.terminate) {
		chromium.terminate ();
	}
	else if (d.start) {
		start_chromium (chromium, d.start_url, d.clear_files);
	}
}

void Controller::Impl::start_chromium (QProcess & chromium, const string & url, bool clear_files) 
{
	// First make sure the preferences JSON file is copied into the
	// user data dir
	
	const QString user_data_dir (settings.data_dir);
	
	// I'm not sure what Chromium means by "Default" here
	const QString chromium_default_dir = user_data_dir + "/Default";
	
	// Make sure that directory exists
	QDir ().mkpath (chromium_default_dir);
	
	if (clear_files) {
		// Copy the Preferences file in there to whitelist test.webrtc.org
		// for microphone and camera access. (TODO: Add the VirtuSense domain)
		// If it fails, no big deal.
		
		QString pref_src ("installed-version/AlertWatch/chromium-preferences.json");
		
		switch (Platform::get ()) {
			case Platform::Platform::Nuc:
				pref_src = "installed-version/AlertWatch/chromium-preferences-nuc.json";
				break;
			case Platform::Platform::Persee: {
				// Remove some lock files that can cause Chromium to think another instance
				// is running
				// Not sure what causes these
				
				const QStringList lock_files = {
					"SingletonCookie",
					"SingletonLock",
					"SingletonSocket",
				};
				
				for (const auto filename: lock_files) {
					QFile::remove (user_data_dir + "/" + filename);
				}
			} break;
			default:
				
				break;
		}
		
		{
			const auto src = pref_src;
			const auto dest = chromium_default_dir + "/Preferences";
			const auto temp = dest + ".temp";
			
			QFile::remove (temp);
			QFile::copy (src, temp);
			rename (temp.toUtf8 ().constData (), dest.toUtf8 ().constData ());
		}
	}

	QStringList args = {
		// Run Chromium in app mode
		// "--app=" + QString::fromUtf8 (QByteArray::fromStdString (url)),
		QString::fromUtf8 (QByteArray::fromStdString (url)),
		// Disable the xfce password store
		"--password-store=basic",
		// Use a custom data dir, default as /home/vst/snap/chromium/common/chromium-vst
		// so it won't open our tab in any other Chromium process
		"--user-data-dir=" + user_data_dir,
	};

	if (settings.show_chromium_debug) {
		logger.line (io, "Opening Chromium to " + url);
	}

	// Force kiosk mode (fullscreen)
	if (!settings.disable_fullscreen_chromium) {
		args.push_back ("--kiosk");
	}

	const QString chromium_name (Platform::chromium_name ());

	// A variable for QProcess environment audio output setting on NUC
	QProcessEnvironment audio_env = QProcessEnvironment::systemEnvironment ();

	switch (Platform::get ()) {
		case Platform::Platform::Persee:
			// Force it to use our dmix device
			args.push_back ("--alsa-output-device=dmix_44");
			break;
		case Platform::Platform::Nuc:
			// Insert the new audio environment setting
			audio_env.insert ("PULSE_SINK", "alsa_output.pci-0000_00_1f.3.hdmi-stereo");
			// Set audio output sink to hdmi for this current chromium process
			chromium.setProcessEnvironment (audio_env);
			break;
		default:
			break;
	}

	chromium.start (chromium_name, args);

	TracyMessageL ("Started Chromium");

	if (!settings.show_chromium_debug) {
		chromium.closeReadChannel (QProcess::StandardOutput);
		chromium.closeReadChannel (QProcess::StandardError);
	}

	if (Platform::get () == Platform::Platform::Persee) {
		// Also crank up the mic gain in ALSA
		QProcess::startDetached (
			"alsactl",
			QStringList{
				"--file",
				"installed-version/AlertWatch/asound.state",
				"restore",
			});
	}
}

Controller::Controller (const Settings & s, IoThread & io, const DayLogger & l):
	p_impl (make_unique <Impl> (s, io, l))
{}

Controller::~Controller () = default;

bool Controller::subprocess_is_running () const 
{
	return p_impl->subprocess_is_running ();
}

void Controller::set_url (
	const string & url,
	int64_t now_ms
)
{
	p_impl->set_url (url, now_ms);
}

string Controller::get_url () const {
	return p_impl->get_url ();
}

bool check_test_case (const DecisionOutput & a, const DecisionOutput & e) {
	if (a.chromium_a != e.chromium_a) {
		cerr << "chromium_a didn't match" << endl;
		return false;
	}
	if (a.chromium_b != e.chromium_b) {
		cerr << "chromium_b didn't match" << endl;
		return false;
	}
	
	return true;
}

struct TestCase {
	string id;
	DecisionInput input;
	DecisionOutput expected;
};

int test_logic () {
	bool any_failed = false;
	DecisionState decision_state;
	
	const vector <TestCase> cases_happy_path {
		TestCase {
			"H001", // Just started up
			DecisionInput {
				// The DecisionState is overridden for the happy paths
				DecisionState (),
				"",
				0,
				false,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision::make_start ("about:blank"),
				ProcessDecision (),
			},
		},
		TestCase {
			"H002", // Idle
			DecisionInput {
				DecisionState (),
				"",
				1000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"H003", // Server wants Chromium on, start timer
			DecisionInput {
				DecisionState (),
				"https://example.com",
				2000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"H004", // Timer still running
			DecisionInput {
				DecisionState (),
				"https://example.com",
				16000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"H005", // Start-up timer done
			DecisionInput {
				DecisionState (),
				"https://example.com",
				17000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision::make_ipc_start ("https://example.com"),
			},
		},
		TestCase {
			"H006", // Running call
			DecisionInput {
				DecisionState (),
				"https://example.com",
				17000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"H007", // Running call
			DecisionInput {
				DecisionState (),
				"https://example.com",
				20000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"H008", // Server wants to stop call
			DecisionInput {
				DecisionState (),
				"",
				20000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"H009", // Timer still running
			DecisionInput {
				DecisionState (),
				"",
				34000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"H010", // Chromium actually stops
			DecisionInput {
				DecisionState (),
				"",
				35000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision::make_terminate (),
				ProcessDecision::make_terminate (),
			},
		},
		TestCase {
			"H011", // Chromium stopped
			DecisionInput {
				DecisionState (),
				"",
				35000,
				false,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision::make_start ("about:blank"),
				ProcessDecision (),
			},
		},
		TestCase {
			"H012", // Return to steady state
			DecisionInput {
				DecisionState (),
				"",
				36000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
	};
	
	decision_state = DecisionState ();
	
	for (const auto & test_case: cases_happy_path) {
		Settings settings;
		
		auto input = test_case.input;
		input.state = decision_state;
		
		const auto actual = decide_4 (settings, input);
		if (! check_test_case (actual, test_case.expected)) {
			cout << "ChromiumSubprocess::test_logic case `" << test_case.id << "` failed" << endl;
			cout << "Expected " << test_case.expected.to_desc () << endl;
			cout << "Actual   " << actual.to_desc () << endl;
		}
		
		decision_state = actual.state;
	}
	
	const vector <TestCase> cases_two_calls {
		TestCase {
			"T_001", // Just started up
			DecisionInput {
				// The DecisionState is overridden for the happy paths
				DecisionState (),
				"",
				0,
				false,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision::make_start ("about:blank"),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_002", // Idle
			DecisionInput {
				DecisionState (),
				"",
				1000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_003", // Server wants Chromium on, start timer
			DecisionInput {
				DecisionState (),
				"https://example.com/a",
				2000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_004", // Timer still running
			DecisionInput {
				DecisionState (),
				"https://example.com/a",
				16000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_005", // Start-up timer done
			DecisionInput {
				DecisionState (),
				"https://example.com/a",
				17000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision::make_ipc_start ("https://example.com/a"),
			},
		},
		TestCase {
			"T_006", // Running call
			DecisionInput {
				DecisionState (),
				"https://example.com/a",
				17000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_007", // Running call
			DecisionInput {
				DecisionState (),
				"https://example.com/a",
				20000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_008", // Server wants to restart call
			DecisionInput {
				DecisionState (),
				"https://example.com/b",
				20000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision::make_terminate (),
				ProcessDecision::make_terminate (),
			},
		},
		TestCase {
			"T_009", // Restarting call
			DecisionInput {
				DecisionState (),
				"https://example.com/b",
				20000,
				false,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision::make_start ("about:blank"),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_009_50", // Don't launch the video call tab until the idle URL has been open for 4 seconds
			DecisionInput {
				DecisionState (),
				"https://example.com/b",
				23000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_010", // Restarting call
			DecisionInput {
				DecisionState (),
				"https://example.com/b",
				24000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision::make_ipc_start ("https://example.com/b"),
			},
		},
		TestCase {
			"T_011", // Steady state
			DecisionInput {
				DecisionState (),
				"https://example.com/b",
				24000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_012", // Server wants to stop call, start the delay timer
			DecisionInput {
				DecisionState (),
				"",
				24000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_013", // Timer still running
			DecisionInput {
				DecisionState (),
				"",
				38000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision (),
				ProcessDecision (),
			},
		},
		TestCase {
			"T_014", // Actually stop call
			DecisionInput {
				DecisionState (),
				"",
				39000,
				true,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision::make_terminate (),
				ProcessDecision::make_terminate (),
			},
		},
		TestCase {
			"T_015", // Call stopped
			DecisionInput {
				DecisionState (),
				"",
				39000,
				false,
				false,
			},
			DecisionOutput {
				DecisionState (),
				ProcessDecision::make_start ("about:blank"),
				ProcessDecision (),
			},
		},
	};
	
	decision_state = DecisionState ();
	
	for (const auto & test_case: cases_two_calls) {
		Settings settings;
		
		auto input = test_case.input;
		input.state = decision_state;
		
		const auto actual = decide_4 (settings, input);
		if (! check_test_case (actual, test_case.expected)) {
			cout << "ChromiumSubprocess::test_logic case `" << test_case.id << "` failed" << endl;
			cout << "Input state  " << input.state.to_desc () << endl;
			cout << "Output state " << actual.state.to_desc () << endl;
			cout << "Expected " << test_case.expected.to_desc () << endl;
			cout << "Actual   " << actual.to_desc () << endl;
		}
		
		decision_state = actual.state;
	}
	
	if (any_failed) {
		return 1;
	}
	
	return 0;
}

int test () {
	if (test_logic () != 0) {
		cerr << "test_logic failed" << endl;
		return 1;
	}
	
	return 0;
}

}
