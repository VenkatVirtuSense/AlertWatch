#pragma once

#include <QProcess>
#include <QStringList>

#include "logger_fwd.h"

/// https://wiki.vst.best/en/tech/technical-requirement-docs/sprint-052/trust-customer-certs

namespace VirtuSense::SystemControl::InstallCerts
{
	using namespace std;
	
	/// For use within this module only
	
	struct TickInput
	{
		bool process_running = false;
		bool process_good_exit = false;
	};
	
	/// For use within this module only
	
	struct TickDecision
	{
		QString start;
		bool just_succeeded = false;
		bool just_failed = false;
	};
	
	/// A controller that wraps the subcommand in a subprocess, so that AlertWatch
	/// can programmatically install certs with a simple internal API.
	/// 
	/// Analogous to VirtuSense::TimeZone::Setter.
	
	struct Installer
	{
		/// Generic tick function that kicks off the installer if needed, logs install results,
		/// and idles when everything is good.
		/// 
		/// Returns false if the most recent install failed.
		
		bool tick (const Logger & logger, const QString & trust_certs);
		
		static int test ();
		
	private:
		// The installer subprocess we're controlling
		QProcess process;
		
		// The value of `trust_certs` when we last launched the process
		QString last_certs_attempted;
		bool currently_installing = false;
		bool failed = false;
		
		/// Calling this 'poll' and not 'decide' because it's not const
		TickDecision poll (const TickInput &, const QString & trust_certs);
	};
	
	/// Trust the specified certs and untrust any other AW-managed certs
	
	int cmd_install_certs (const QStringList & args);
	
	/// This does the actual work, but it takes a few seconds. Eventually it
	/// could be done on a worker thread, but AlertWatch doesn't have a good threading
	/// system in place, so it'll be done in a subprocess like the updater is.
	/// 
	/// Return: 0 on success
	
	int install_certs (const QString & trust_certs);
	
	/// Run unit tests for this module. Returns 0 on success
	
	int test ();
}
