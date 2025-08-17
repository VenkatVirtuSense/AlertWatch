#pragma once

#include <string>
#include <QString>

// Outer State
// Watchdog uses this state machine to track version update status and action
// "StartUpdater" action launches an actual Updater process.
namespace Updater {

using namespace std;

enum class EAutoUpdaterAction {
	DoNothing,
	StopUpdater,
	StartUpdater,
	FlipVersions,
};

enum class ExpectedVersionStatus {
	NeedToUpdate,
	
	// No need to update
	
	UpdatesDisabled,
	NoUpdateCommands,
	WaitingForNotificationsServer,
	AlreadyOnExpectedVersion,
	WrongPlatform,
};

ExpectedVersionStatus on_expected_version (
	const QString & expected_version,
	const QString & actual_version,
	const bool enable_auto_updates,
	const int64_t monotonic_time,
	const int32_t update_poll_interval,
	const int64_t last_heartbeat_reply_time,
	const bool update_from_usb
);

}

// Inner State
// This state machine helps an Updater process to track status and decide action
namespace InnerUpdaterDecision {

	using namespace std;
	
	struct Input {
		bool installed = false;
		bool tarball_exist = false; 
		bool unpacked_and_commited = false;
		bool downloaded = false;
		bool verified = false;
		bool renamed = false;
	};

	enum UpdaterState {
		Exit, 

		// pre-check: version already installed / version not installed, but downloaded
		CheckAlreadyInstalled,
		CheckTarballExist,
		TryUnpackAndCommit,

		// Download needed
		Download,

		// post-download
		VerifySig,
		RenameDownloadedTemp,
	};

	string to_fixed_code (const Input &);

	UpdaterState decide(const UpdaterState &, const Input &);

	int test();
}
