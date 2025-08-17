#include "updater_state_machine.h"

#include <iostream>
#include <vector>
#include "platform.h"

namespace Updater {

ExpectedVersionStatus on_expected_version (
	const QString & expected_version,
	const QString & actual_version,
	const bool enable_auto_updates,
	const int64_t monotonic_time,
	const int32_t update_poll_interval,
	const int64_t last_heartbeat_reply_time,
	const bool update_from_usb
) {
	if (! enable_auto_updates) {
		return ExpectedVersionStatus::UpdatesDisabled;
	}
	
	if (expected_version == "") {
		return ExpectedVersionStatus::NoUpdateCommands;
	}
	
	if (monotonic_time < update_poll_interval && last_heartbeat_reply_time == -1 && !update_from_usb)
	{
		// If we haven't heard from the notifications server
		// and haven't been running for 30 seconds,
		// don't obey any SFTP update commands.

		// If we try to update from a USB-updater, do not apply the above restriction
		
		return ExpectedVersionStatus::WaitingForNotificationsServer;
	}
	
	if (expected_version == actual_version) {
		return ExpectedVersionStatus::AlreadyOnExpectedVersion;
	}
	
	if (! Platform::version_suffix_matches (expected_version)) {
		return ExpectedVersionStatus::WrongPlatform;
	}
	
	return ExpectedVersionStatus::NeedToUpdate;
}

}

namespace InnerUpdaterDecision {
	UpdaterState decide(const UpdaterState & curr_state, const Input & i) {
		switch (curr_state) {
			case UpdaterState::CheckAlreadyInstalled:
				if (i.installed) {
					return UpdaterState::Exit;
				} else {
					return UpdaterState::CheckTarballExist;
				}
				break;
			case UpdaterState::CheckTarballExist:
				if (i.tarball_exist) {
					return UpdaterState::TryUnpackAndCommit;
				} else {
					return UpdaterState::Download;
				}
			case UpdaterState::TryUnpackAndCommit:
				if (i.unpacked_and_commited) {
					return UpdaterState::CheckAlreadyInstalled;
				} else {
					return UpdaterState::Exit;
				}
				break;
			case UpdaterState::Download:
				if (i.downloaded) {
					return UpdaterState::VerifySig;
				} else {
					return UpdaterState::Download;
				}
				break;
			case UpdaterState::VerifySig:
				if (i.verified) {
					return UpdaterState::RenameDownloadedTemp;
				} else {
					return UpdaterState::Download;
				}
				break;
			case UpdaterState::RenameDownloadedTemp:
				if (i.renamed) {
					return UpdaterState::CheckTarballExist;
				} else {
					return UpdaterState::Download;
				}
				break;
		}
		return UpdaterState::CheckAlreadyInstalled;
	}

	// Unit Test

	struct OutputTestable {
		UpdaterState inner;

		OutputTestable e() const {
			auto x = *this;
			x.inner = UpdaterState::Exit;
			return x;
		}
		
		OutputTestable ci() const {
			auto x = *this;
			x.inner = UpdaterState::CheckAlreadyInstalled;
			return x;
		}

		OutputTestable ct() const {
			auto x = *this;
			x.inner = UpdaterState::CheckTarballExist;
			return x;
		}
		
		OutputTestable uc() const {
			auto x = *this;
			x.inner = UpdaterState::TryUnpackAndCommit;
			return x;
		}
		
		OutputTestable d() const {
			auto x = *this;
			x.inner = UpdaterState::Download;
			return x;
		}
		
		OutputTestable v() const {
			auto x = *this;
			x.inner = UpdaterState::VerifySig;
			return x;
		}

		OutputTestable r() const {
			auto x = *this;
			x.inner = UpdaterState::RenameDownloadedTemp;
			return x;
		}
	};

	string to_fixed_code(const Input & x) {
		string s("000000");
		size_t i = 0;
		
		s [i] = x.installed      			? 'I' : '-';
		i++;
		s [i] = x.tarball_exist       		? 'T' : '-';
		i++;
		s [i] = x.unpacked_and_commited 	? 'U' : '-';
		i++;
		s [i] = x.downloaded     			? 'D' : '-';
		i++;
		s [i] = x.verified     				? 'V' : '-';
		i++;
		s [i] = x.renamed     				? 'R' : '-';
		i++;
		
		return s;
	}

	int test() {
		Input input;
		UpdaterState state;

		struct Step {
			string id;
			Input input;
			UpdaterState state;
			UpdaterState actual;
			UpdaterState expected;
		};
		
		vector<Step> recorded_steps;
		auto expect = [&] (string id, OutputTestable expected) {
			const auto actual = decide(state, input);
			recorded_steps.push_back (Step {
				id,
				input,
				state,
				actual,
				expected.inner,
			});
			return actual;
		};
		
		OutputTestable base;

		state = UpdaterState::CheckAlreadyInstalled;

		{
			const auto temp_input = input;

			// if version already installed, exiting
			input.installed = true;
			expect ("001", base.e());

			input = temp_input;
		}

		state = expect ("002", base.ct());

		{
			// if tarball exist

			const auto temp_input = input;
			const auto temp_state = state;

			input.tarball_exist = true;
			state = expect ("002.001", base.uc());

			{
				// if errors occur when unpack or commit, exiting
				input.unpacked_and_commited = false;
				expect ("002.002", base.e());
			}

			input.unpacked_and_commited = true;
			state = expect ("002.003", base.ci());

			{
				// if version already installed, exiting
				input.installed = true;
				expect ("002.004", base.e());
			}

			// if not, should go back to CheckTarballExist state
			input.installed = false;
			expect ("002.005", base.ct());

			input = temp_input;
			state = temp_state;
		}

		// if tarball doesn't exist

		input.tarball_exist = false;
		state = expect ("003", base.d());

		{
			// if download fail
			input.downloaded = false;
			expect ("003.001", base.d());
		}

		// if download success

		input.downloaded = true;
		state = expect ("004", base.v());

		{
			// if verification fail
			input.verified = false;
			expect ("004.001", base.d());
		}

		// if verification success

		input.verified = true;
		state = expect ("005", base.r());

		{
			// if rename fail
			input.renamed = false;
			expect ("005.001", base.d());
		}

		// if rename success

		input.renamed = true;
		state = expect ("006", base.ct());
		
		// if tarball doesn't exist, should go back to Download state
		// if tarball exist

		input.tarball_exist = true;
		state = expect ("007", base.uc());

		// if errors occur when unpack or commit, Updater::run will return
		// if no errors, continue

		input.unpacked_and_commited = true;
		state = expect ("008", base.ci());

		// if version already installed, Updater::run will return
		// if not, should go back to CheckTarballExist state
		
		bool any_failed = false;
		for (const auto & step: recorded_steps) {
			if (step.actual != step.expected) {
				cout << "Error: `test` failed case `" << step.id << "`" << endl;
				cout << "Input, State:    " << to_fixed_code (step.input) << ", " << step.state << endl;
				cout << "Expected: " << step.expected << endl;
				cout << "Actual:   " << step.actual << endl;
				
				any_failed = true;
			}
		}
		if (any_failed) {
			return 1;
		}
		
		return 0;
	}
}
