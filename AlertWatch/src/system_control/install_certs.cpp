#include "install_certs.h"

#include "unistd.h"

#include <iostream>

#include <QDebug>
#include <QDir>
#include <QProcess>

#include "logger.h"

namespace VirtuSense::SystemControl::InstallCerts
{
	bool Installer::tick (
		const Logger & logger, 
		const QString & trust_certs
	)
	{
		TickInput input;
		input.process_running = process.state () != QProcess::NotRunning;
		input.process_good_exit = 
			process.exitStatus () == QProcess::NormalExit && 
			process.exitCode () == 0;
		
		const auto decision = poll (input, trust_certs);
		
		if (! decision.start.isEmpty ())
		{
			process.start ("sudo", QStringList
			{
				"--non-interactive",
				"installed-version/AlertWatch/AlertWatch",
				"install-certs",
				decision.start,
			});
		}
		if (decision.just_succeeded)
		{
			logger.write_line ("EQYELIFZ Certs installed");
		}
		if (decision.just_failed)
		{
			logger.write_line ("G2M45M7Q Failed to install certs");
		}
		
		return ! failed;
	}
	
	TickDecision Installer::poll (const TickInput & input, const QString & trust_certs)
	{
		TickDecision decision;
		
		if (trust_certs.isEmpty ())
		{
			return decision;
		}
		
		if (currently_installing && ! input.process_running)
		{
			// Installer finished
			currently_installing = false;
			
			if (input.process_good_exit) 
			{
				// Good
				decision.just_succeeded = true;
			}
			else
			{
				// Bad
				failed = true;
				decision.just_failed = true;
			}
		}
		
		if (trust_certs != last_certs_attempted)
		{
			last_certs_attempted = trust_certs;
			currently_installing = true;
			decision.start = trust_certs;
			failed = false;
			return decision;
		}
		
		return decision;
	}
	
	int cmd_install_certs (const QStringList & args)
	{
		if (args.size () < 3)
		{
			cerr << "Error: Missing required arguments" << endl;
			cerr << "Example usage: AlertWatch install-certs 10113000" << endl;
			return 1;
		}
		
		// Arg 0 = "AlertWatch" exe name
		// Arg 1 = "install-certs" subcommand name
		
		const auto & trust_certs = args [2];
		
		return install_certs (trust_certs);
	}
	
	/// Copies 1 single cert, returns 0 on success
	
	int copy_cert (const QString & src)
	{
		const auto name = QFileInfo (src).fileName ();
		const QDir dest_dir ("/usr/local/share/ca-certificates/vst_alertwatch.partial");
		const auto dest = dest_dir.filePath (name);
		
		// qDebug () << src << dest;
		
		if (! QFile::copy (src, dest))
		{
			return 1;
		}
		
		return 0;
	}
	
	/// This copies the customer certs into `vst_alertwatch.partial`.
	/// I broke it out into its own function so that all the syncing and renaming logic
	/// in `install_certs` could stay in one place without having this in the middle of it.
	/// 
	/// Return: 0 on success
	
	int copy_certs (const QString & trust_certs)
	{
		if (trust_certs == "none")
		{
			// Don't copy anything. The install process will delete any old certs
			// that we don't want to trust any more.
		}
		else if (trust_certs == "mitmproxy")
		{
			// Special case for dev systems - Copy the system's self-signed cert for
			// mitmproxy, a Python debugging server we can use to test this code.
			
			// Can't use $HOME here because it's set to `/root` when using sudo.
			
			const QString src ("/home/vst/.mitmproxy/mitmproxy-ca-cert.pem");
			
			// I think the files must end in .crt for `update-ca-certificates`.
			const QString dest ("/usr/local/share/ca-certificates/vst_alertwatch.partial/mitmproxy-ca-cert.crt");
			
			if (! QFile::copy (src, dest))
			{
				return 1;
			}
		}
		else if (trust_certs == "10113000")
		{
			// https://wiki.vst.best/en/tech/reference/per-site/10113000
			
			// These must be separate files for `update-ca-certificates` to pick them up
			for (const auto & src: QStringList {
				"installed-version/AlertWatch/certs/10113000/22_79_B7_D9.crt",
				"installed-version/AlertWatch/certs/10113000/50_00_2D_04.crt",
				"installed-version/AlertWatch/certs/10113000/F6_1D_7E_0A.crt",
			})
			{
				if (copy_cert (src) != 0)
				{
					return 1;
				}
			}
		}
		else
		{
			cerr << "ULHTPP74 Unknown customer serial number" << endl;
			return 1;
		}
		
		return 0;
	}
	
	int install_certs (const QString & trust_certs)
	{
		if (trust_certs == "")
		{
			// The default is to not control the certificates, same as older versions of AlertWatch.
			
			return 0;
		}
		
		// These can't be const because renaming subdirs changes the directory.
		
		QDir system_certs ("/usr/local/share/ca-certificates");
		
		// AlertWatch stores all the certs it manages in a subdirectory,
		// so that we can easily delete it and recreate it to ensure our old certs
		// are un-trusted after a change.
		// 
		// This also allows us to theoretically cooperate with other software that uses that
		// dir, like the system agent.
		
		const QDir managed_certs ("/usr/local/share/ca-certificates/vst_alertwatch");
		
		QDir ("/usr/local/share/ca-certificates/vst_alertwatch.partial").removeRecursively ();
		
		if (! system_certs.mkdir ("vst_alertwatch.partial"))
		{
			cerr << "Y6ZCEXJU Failed to re-create temp certs dir. Try again with sudo?" << endl;
			return 1;
		}
		
		if (copy_certs (trust_certs) != 0)
		{
			// If copy_certs fails and we bail out here, the old certs haven't been touched,
			// so they'll stay in place.
			
			cerr << "NLCP7MKM" << endl;
			return 1;
		}
		
		// Sync so that if we lose power here, the new certs are synced to disk before we
		// delete .old, which could maybe contain useful certs if there was already a strange
		// power loss corruption.
		// 
		// I didn't prove this can happen, I'm just trying to be careful.
		
		sync ();
		
		// Keep the old certs around just in case something odd happens.
		// Like if we power cycle during this, we don't want to come up with no
		// valid certs at all.
		
		QDir ("/usr/local/share/ca-certificates/vst_alertwatch.old").removeRecursively ();
		
		if (system_certs.exists ("vst_alertwatch"))
		{
			if (! system_certs.rename ("vst_alertwatch", "vst_alertwatch.old"))
			{
				cerr << "2UIU7S52" << endl;
				return 1;
			}
		}
		
		// No sync here because the exact path shouldn't matter to `update-ca-certificates`.
		
		if (! system_certs.rename ("vst_alertwatch.partial", "vst_alertwatch"))
		{
			cerr << "236RXLY7 Could not rename managed_certs_temp into place." << endl;
			return 1;
		}
		
		// Sync so that if we lose power here, the new certs should be synced to disk
		// before we delete the old ones.
		// 
		// Lesson learned from the updater. It's only a little superstitious because
		// I was not able to fully replicate it.
		// https://wiki.vst.best/en/tech/technical-requirement-docs/sprint-037/fix-update-corruption
		
		sync ();
		
		if (! QDir ("/usr/local/share/ca-certificates/vst_alertwatch.old").removeRecursively ())
		{
			cerr << "YJO6LT5B" << endl;
			return 1;
		}
		
		QProcess::execute ("update-ca-certificates");
		
		return 0;
	}
	
	int test ()
	{
		if (Installer::test () != 0)
		{
			cerr << "CA4N6UHK" << endl;
			return 1;
		}
		
		return 0;
	}
	
	int Installer::test ()
	{
		// If input is empty, do nothing
		
		{
			// Given
			Installer x;
			TickInput input;
			input.process_running = false;
			input.process_good_exit = false;
			
			// When
			const auto decision = x.poll (input, "");
			
			// Then
			if (x.failed)
			{
				return 1;
			}
			if (decision.start != "")
			{
				return 1;
			}
		}
		
		{
			// Given
			Installer x;
			TickInput input;
			input.process_running = true;
			input.process_good_exit = false;
			
			// When
			const auto decision = x.poll (input, "");
			
			// Then
			if (x.failed)
			{
				return 1;
			}
			if (decision.start != "")
			{
				return 1;
			}
		}
		
		{
			// Given
			Installer x;
			TickInput input;
			input.process_running = false;
			input.process_good_exit = true;
			
			// When
			const auto decision = x.poll (input, "");
			
			// Then
			if (x.failed)
			{
				return 1;
			}
			if (decision.start != "")
			{
				return 1;
			}
		}
		
		// Happy path
		
		{
			Installer x;
			
			TickInput input;
			input.process_running = false;
			input.process_good_exit = false;
			
			{
				const auto decision = x.poll (input, "10113000");
				
				if (x.failed)
				{
					return 1;
				}
				if (decision.start != "10113000")
				{
					return 1;
				}
			}
			
			input.process_running = true;
			
			{
				const auto decision = x.poll (input, "10113000");
				
				if (x.failed)
				{
					return 1;
				}
				if (decision.start != "")
				{
					return 1;
				}
			}
			
			input.process_running = false;
			input.process_good_exit = true;
			
			{
				const auto decision = x.poll (input, "10113000");
				
				if (x.failed)
				{
					return 1;
				}
				if (decision.start != "")
				{
					return 1;
				}
			}
			
			{
				const auto decision = x.poll (input, "10113000");
				
				if (x.failed)
				{
					return 1;
				}
				if (decision.start != "")
				{
					return 1;
				}
			}
			
			{
				const auto decision = x.poll (input, "none");
				
				if (x.failed)
				{
					return 1;
				}
				if (decision.start != "none")
				{
					return 1;
				}
			}
			
			input.process_running = true;
			
			{
				const auto decision = x.poll (input, "none");
				
				if (x.failed)
				{
					return 1;
				}
				if (decision.start != "")
				{
					return 1;
				}
			}
		}
		
		return 0;
	}
}
