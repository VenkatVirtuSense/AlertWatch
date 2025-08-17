#include "log-deleter.h"

#include <algorithm>
#include <stdio.h>
#include <stdint.h>

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QHash>
#include <QString>
#include <QVector>

#include "json.hpp"
#include "Tracy.hpp"

#include "utils.h"

namespace LogDeleter {

using json = nlohmann::json;
using namespace std;

struct ChalkEntry {
	QString name;
	
	// Bytes
	
	int64_t size;
	
	// Divided down to seconds
	
	int64_t mtime;
	
	int64_t chalk;
	
	bool changed_since (const ChalkEntry & old) const {
		return size != old.size || mtime != old.mtime;
	}
};

struct ChalkIndex {
	int version;
	QHash <QString, ChalkEntry> entries;
	
	int64_t total_size () const {
		int64_t total = 0;
		
		for (const ChalkEntry & e: entries) {
			total += e.size;
		}
		
		return total;
	}
};



struct IndexChanges {
	int64_t num_changed = 0;
	int64_t num_new = 0;
	int64_t num_same = 0;
	
	int64_t total_changes () const {
		return num_changed + num_new;
	}
	
	bool any () const {
		return total_changes () > 0;
	}
};

ChalkIndex scan_disk (const Config & cfg) {
	ChalkIndex index;
	index.version = 1;
	
	const auto & sd = cfg.sd_path;
	
	QVector <QString> scan_stack {
		//sd + "/alertLogs",
		//sd + "/Alerts",
		sd + "/alert_watch_logs",
		sd + "/virtu_alert_output",
		sd + "/curlLog",
		//sd + "/DashVideos",
		//sd + "/recordings",
		//sd + "/TraingSample",
	};
	
	while (! scan_stack.isEmpty ()) {
		QDir d (scan_stack.last ());
		//qDebug() << d.path () << d.exists ();
		
		scan_stack.pop_back ();
		
		const auto entries = d.entryInfoList (QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
		
		for (const auto & entry: entries) {
			//qDebug() << entry.filePath ();
			if (entry.isDir ()) {
				scan_stack.push_back (entry.filePath ());
			}
			else if (entry.isFile ()) {
				index.entries [entry.filePath ()] = ChalkEntry {
					entry.filePath (),
					entry.size (),
					entry.lastModified ().toUTC ().toMSecsSinceEpoch () / 1000,
					0,
				};
			}
		}
	}
	
	return index;
}

ChalkIndex load_index (const QString & filename) {
	ChalkIndex index;
	index.version = 1;
	
	const auto s = readFileToStdString (filename);
	if (s.empty ()) {
		return index;
	}
	
	try {
		const json j = json::parse (s);
		index.version = j ["version"];
		
		if (index.version != 1) {
			return index;
		}
		
		const auto & entries = j ["entries"];
		
		for (const auto & entry: entries) {
			const string name = entry ["name"];
			
			ChalkEntry e;
			e.name = QString::fromUtf8 (name.c_str ());
			e.size  = entry ["size"];
			e.mtime = entry ["mtime"];
			e.chalk = entry ["chalk"];
			
			index.entries [QString::fromUtf8 (name.c_str ())] = e;
		}
	}
	catch (const json::exception &) {
		
	}
	
	return index;
}

void save_index (const Config & cfg, const ChalkIndex & index) {
	const QString filename (Platform::log_index_path ());
	const auto temp_filename = filename + ".temp";
	
	json entries;
	
	for (auto i = index.entries.constBegin (); i != index.entries.constEnd (); i++) {
		json entry;
		
		auto v = i.value ();
		
		entry ["name"] = i.key ().toUtf8 ().toStdString ();
		entry ["size"] = v.size;
		entry ["mtime"] = v.mtime;
		entry ["chalk"] = v.chalk;
		
		entries.push_back (entry);
	}
	
	json j;
	
	j ["version"] = index.version;
	j ["entries"] = entries;
	
	const auto s = j.dump (4);
	
	{
		QFile f (temp_filename);
		f.open (QFile::WriteOnly);
		
		f.write (s.data (), s.size ());
	}
	
	const auto temp = temp_filename.toUtf8 ();
	const auto dest = filename.toUtf8 ();
	
	rename (temp.constData (), dest.constData ());
	
	//qDebug() << "Saved ChalkIndex version" << index.version;
	if (false && cfg.enable_debug) {
		qDebug() << "Bytes of log files indexed:" << index.total_size ();
	}
}

IndexChanges update_index (const ChalkIndex & old_index, ChalkIndex & new_index) {
	const auto & old_entries = old_index.entries;
	auto & new_entries = new_index.entries;
	
	IndexChanges changes;
	
	for (auto i = new_entries.begin (); i != new_entries.end (); i++) 
	{
		const auto name = i.key ();
		const auto old_entry = old_entries.find (name);
		
		if (old_entry == old_entries.constEnd ()) {
			// File is new to us, keep whatever scan_disk found
			
			changes.num_new += 1;
		}
		else if (i.value ().changed_since (old_entry.value ())) {
			// File changed, keep the new metadata but erase all chalk marks
			
			i.value ().chalk = 0;
			changes.num_changed += 1;
		}
		else {
			// Old index has seen the file in the same state before,
			// add a chalk mark
			
			i.value ().chalk = old_entry.value ().chalk + 1;
			changes.num_same += 1;
		}
	}
	
	return changes;
}

// Positive means a is older, negative means b is older
// This can be wrong if the dates are not yyyy-mm-dd-hh-mm-ss

bool chalk_sorter (const ChalkEntry & a, const ChalkEntry & b) {
	if (a.chalk > b.chalk) {
		return true;
	}
	else if (a.chalk < b.chalk) {
		return false;
	}
	else if (a.name < b.name) {
		return true;
	}
	else if (a.name > b.name) {
		return false;
	}
	return false;
}

QVector <QString> find_deletion_candidates (const ChalkIndex & index, int64_t bytes_to_delete) {
	int64_t sum = 0;
	
	auto entries = index.entries.values ();
	
	std::sort (entries.begin (), entries.end (), chalk_sorter);
	
	QVector <QString> results;
	
	for (const auto & e: entries) {
		if (sum >= bytes_to_delete) {
			break;
		}
		
		results.push_back (e.name);
		sum += e.size;
	}
	
	return results;
}

void delete_old_logs (const Config & cfg) {
	ZoneScoped;
	
	if (false && cfg.enable_debug) {
		qDebug() << "LogDeleter scanning...";
	}
	
	auto new_index = scan_disk (cfg);
	const auto total_size = new_index.total_size ();
	
	if (cfg.enable_debug) {
		qDebug() << "Log file MiB:" << total_size / 1024 / 1024;
	}
	
	const auto old_index = load_index (Platform::log_index_path ());
	
	// The marks get incremented here
	
	const auto changes = update_index (old_index, new_index);
	
	if (cfg.enable_debug) {
		qDebug() << "Log changes since last scan:" << changes.total_changes ();
	}
	
	// If the files take more than "high" bytes, delete until 
	// they take less than "low" bytes.
	// Low <= high
	
	if (total_size >= cfg.limit_high_mib * 1024 * 1024) {
		const auto to_delete = find_deletion_candidates (new_index, total_size - cfg.limit_low_mib * 1024 * 1024);
		
		if (cfg.enable_delete) {
			if (cfg.enable_debug) {
				qDebug() << "Log files to delete:" << to_delete.size ();
			}
			for (const auto & e: to_delete) {
				QFile::remove (e);
			}
		}
		else {
			if (cfg.enable_debug) {
				for (const auto & e: to_delete) {
					qDebug () << e;
				}
			}
		}
	}
	
	save_index (cfg, new_index);
}

}
