use std::collections::{HashSet, HashMap};
use std::cmp::min;
use std::error::Error;
use std::io;
use std::iter::FromIterator;

use csv::{ReaderBuilder, StringRecord};
use rand::Rng;
use structopt::StructOpt;

#[derive (Eq, Hash, Ord, PartialEq, PartialOrd)]
struct BranchConfig {
	version_commit: String,
	settings: Option <String>,
}

#[derive (Clone, Debug)]
struct Run {
	machine_id: String,
	
	// Used to be cycle start time but that was useless and confusing
	_test_time: String,
	version_commit: String,
	version_nick: String,
	case_hash: String,
	case_nick: String,
	passed: bool,
	_us_1: String,
	_us_2: String,
	reason: String,
	branch_settings: Option <String>,
}

impl Run {
	pub fn branch_config (&self) -> BranchConfig {
		BranchConfig {
			version_commit: self.version_commit.clone (),
			settings: self.branch_settings.clone (),
		}
	}
}

fn columns_to_run (record: StringRecord) -> Option <Run> {
	if record.len () < 10 {
		return None;
	}
	
	Some (Run {
		machine_id: record [0].to_owned (),
		_test_time: record [1].to_owned (),
		version_commit: record [2].to_owned (),
		version_nick: record [3].to_owned (),
		case_hash: record [4].to_owned (),
		case_nick: record [5].to_owned (),
		passed: &record [6] == "passed",
		_us_1: record [7].to_owned (),
		_us_2: record [8].to_owned (),
		reason: record [9].to_owned (),
		branch_settings: record.get (10).map (|c| c.to_owned ()),
	})
}

fn process_input <'a> () -> Result <Vec <Run>, Box <dyn Error>> {
	// Build the CSV reader and iterate over each record.
	let mut rdr = ReaderBuilder::new ()
		.comment (Some (b'#'))
		.flexible (true)
		.from_reader (io::stdin ());
	
	let mut runs = Vec::<Run>::new ();
	
	for result in rdr.records () {
		// The iterator yields Result<StringRecord, Error>, so we check the
		// error here.
		let record = result?;
		
		match columns_to_run (record) {
			None => panic! ("Couldn't parse"),
			Some (run) => {
				runs.push (run);
			},
		}
	}
	Ok (runs)
}

struct Nicks {
	cases: HashMap <String, HashSet <String>>,
	versions: HashMap <String, HashSet <String>>,
}

fn pretty_print_nick <'a> (
	nicks: &HashMap <String, HashSet <String>>,
	hash: &String
) -> String 
{
	match nicks.get (hash) {
		None => panic! ("Can't get nickname"),
		Some (set) => {
			if set.len () == 1 {
				set.iter ().next ().unwrap ().clone ()
			}
			else {
				String::from ("???")
			}
		},
	}
}

fn get_nicks <'a> (runs: &[Run]) -> Nicks {
	let mut cases = HashMap::new ();
	let mut versions = HashMap::new ();
	
	for run in runs.iter () {
		match cases.get_mut (&run.case_hash) {
			None => {
				let mut h = HashSet::new ();
				h.insert (run.case_nick.clone ());
				cases.insert (run.case_hash.clone (), h);
			},
			Some (h) => {
				h.insert (run.case_nick.clone ());
			},
		}
		
		match versions.get_mut (&run.version_commit) {
			None => {
				let mut h = HashSet::new ();
				h.insert (run.version_nick.clone ());
				versions.insert (run.version_commit.clone (), h);
			},
			Some (h) => {
				h.insert (run.version_nick.clone ());
			},
		}
	}
	
	Nicks {
		cases,
		versions,
	}
}

enum RunResult {
	Passed,
	
	// All these are failures
	
	FalsePositive,
	FalseNegative,
	Crashed,
	
	// Catch-all failure that the formatter couldn't recognize
	
	Failed,
}

#[derive (Debug)]
struct CaseScore {
	passed: u32,
	false_positives: u32,
	false_negatives: u32,
	crashes: u32,
	total: u32,
}

impl std::fmt::Display for CaseScore {
	fn fmt (&self, f: &mut std::fmt::Formatter) -> std::fmt::Result {
		write! (f, "{:>3}% {} Passed", self.percent () as u32, self.passed)?;
		
		if self.crashes > 0 {
			write! (f, " {} Crashed", self.crashes)?;
		}
		if self.unknown_failures () > 0 {
			write! (f, " {} Unknown", self.unknown_failures ())?;
		}
		if self.false_negatives > 0 {
			write! (f, " {} FN", self.false_negatives)?;
		}
		if self.false_positives > 0 {
			write! (f, " {} FP", self.false_positives)?;
		}
		
		Ok (())
	}
}

impl Default for CaseScore {
	fn default () -> Self {
		Self {
			passed: 0,
			total: 0,
			false_positives: 0,
			false_negatives: 0,
			crashes: 0,
		}
	}
}

impl CaseScore {
	fn percent (&self) -> f32 {
		self.passed as f32 * 100.0 / self.total as f32
	}
	
	fn unknown_failures (&self) -> u32 {
		self.total - self.passed - self.false_positives - self.false_negatives - self.crashes
	}
	
	fn perfect (&self) -> bool {
		self.passed == self.total
	}
	
	fn add (&mut self, run: RunResult) {
		use RunResult::*;
		
		self.total += 1;
		
		match run {
			Passed => self.passed += 1,
			FalsePositive => self.false_positives += 1,
			FalseNegative => self.false_negatives += 1,
			Crashed => self.crashes += 1,
			Failed => (),
		}
	}
}

impl From <RunResult> for CaseScore {
	fn from (run: RunResult) -> Self {
		let mut x = Self::default ();
		
		x.add (run);
		
		x
	}
}

fn match_allowlist <'a> (wl: &Option <Vec <String>>, needle: &str) -> bool {
	match wl {
		None => true,
		Some (w) => {
			let mut found = false;
			for hay in w.iter () {
				if &needle [0..min (hay.len (), needle.len ())] == hay {
					found = true;
					break;
				}
			}
			
			found
		},
	}
}

fn score_runs (
	runs: &[Run], 
	allowed_cases: &Option <Vec <String>>, 
	allowed_versions: &Option <Vec <String>>,
	allowed_machines: &Option <Vec <String>>,
) -> HashMap <String, HashMap <String, CaseScore>> 
{
	let mut scores = HashMap::new ();
	
	for run in runs.iter () {
		let interesting = true;
		
		let interesting = interesting && (match_allowlist (allowed_cases, &run.case_hash) || match_allowlist (allowed_cases, &run.case_nick));
		
		let interesting = interesting && (match_allowlist (allowed_versions, &run.version_commit) || match_allowlist (allowed_versions, &run.version_nick));
		
		let interesting = interesting && (match_allowlist (allowed_machines, &run.machine_id));
		
		if interesting {
			let run_score = if run.passed {
				RunResult::Passed
			}
			else if run.reason == "Alert crashed" {
				RunResult::Crashed
			}
			else if run.reason == "1 events unexpected" {
				RunResult::FalsePositive
			}
			else if run.reason == "1 events missing" {
				RunResult::FalseNegative
			}
			else if run.reason == "2 events missing" {
				RunResult::FalseNegative
			}
			else {
				RunResult::Failed
			};
			
			match scores.get_mut (&run.version_commit) {
				None => {
					let mut h = HashMap::new ();
					let score = CaseScore::from (run_score);
					h.insert (run.case_hash.clone (), score);
					scores.insert (run.version_commit.clone (), h);
				},
				Some (h) => {
					match h.get_mut (&run.case_hash) {
						None => {
							let score = CaseScore::from (run_score);
							h.insert (run.case_hash.clone (), score);
						},
						Some (h) => {
							h.add (run_score);
						}
					}
				},
			}
		}
	}
	
	scores
}

fn test_endless_heuristic () {
	let ground_values = vec! [
		100,
		59,
		25,
		100,
		100,
		100,
		100,
		73,
		100,
		100,
		82,
		100,
		100,
		100,
		100,
		100,
	];
	
	let mut rng = rand::thread_rng();
	
	let mut scores = vec! [];
	scores.resize_with (ground_values.len (), || CaseScore::default ());
	
	let mut trials_used = 0;
	
	for _ in 0..100 {
		for i in 0..ground_values.len () {
			let value = rng.gen_range (0, 100);
			scores [i].total += 1;
			scores [i].passed += if value < ground_values [i] { 1 } else { 0 };
			
			trials_used += 1;
		}
		
		println! ("{:?}", Vec::from_iter (scores.iter ().map (|s| s.percent () as u32)));
	}
	
	println! ("Used {} trials", trials_used);
}

#[derive (StructOpt, Debug)]
#[structopt (name = "test-formatter")]
struct Opt {
	#[structopt(long)]
	cases: Option <Vec <String>>,
	
	#[structopt(long)]
	versions: Option <Vec <String>>,
	
	#[structopt(long)]
	machines: Option <Vec <String>>,
	
	#[structopt(long)]
	test_endless_heuristic: bool,
	
	#[structopt(long)]
	test_oriented: bool,
}

fn test_oriented (runs: &[Run], opt: &Opt) {
	let runs = runs.iter ().filter (|r| match_allowlist (&opt.machines, &r.machine_id)).collect::<Vec <_>> ();
	
	let case_hashes: HashSet <String> = HashSet::from_iter (runs.iter ()
	.filter (|r| match_allowlist (&opt.cases, &r.case_hash))
	.map (|r| String::from (&r.case_hash [0..8]))
	);
	let case_hashes = {
		let mut case_hashes = case_hashes.iter ().collect::<Vec <_>> ();
		case_hashes.sort ();
		case_hashes
	};
	
	for case_hash in &case_hashes {
		let runs = runs.iter ().filter (|r| &r.case_hash [0..8] == &case_hash[..]).collect::<Vec <_>> ();
		
		let branches: HashSet <BranchConfig> = HashSet::from_iter (runs.iter ()
		.filter (|r| match_allowlist (&opt.versions, &r.version_commit))
		.map (|r| r.branch_config ())
		);
		
		let branches = {
			let mut branches = branches.iter ().collect::<Vec <_>> ();
			branches.sort ();
			branches
		};
		
		println! ("Case {}", case_hash);
		
		let mut last_version = None;
		
		for branch in branches {
			let runs = runs.iter ().filter (|r| &r.branch_config () == branch).collect::<Vec <_>> ();
			let fail_count = runs.iter ().filter (|r| ! r.passed).count ();
			let pass_count = runs.len () - fail_count;
			
			let pass_char = if fail_count == 0 {
				" "
			}
			else {
				"x"
			};
			
			let pass_percent = 100 * pass_count / runs.len ();
			
			let should_print_version = match last_version {
				None => true,
				Some (lv) => lv != branch.version_commit,
			};
			
			let version = if should_print_version {
				format! ("Branch {},", &branch.version_commit [0..8])
			}
			else {
				format! ("                ")
			};
			
			let settings = match &branch.settings {
				None => "",
				Some (s) => s,
			};
			
			println! ("  {} {:>3}% {} Settings {}", pass_char, pass_percent, version, settings);
			
			last_version = Some (branch.version_commit.clone ());
		}
	}
}

fn main () {
	let opt = Opt::from_args ();
	
	if opt.test_endless_heuristic {
		test_endless_heuristic ();
		return;
	}
	
	let runs = process_input ().unwrap ();
	
	if opt.test_oriented {
		test_oriented (&runs, &opt);
		return;
	}
	
	let nicks = get_nicks (&runs);
	
	let allowed_cases = &opt.cases;
	let allowed_versions = &opt.versions;
	let allowed_machines = &opt.machines;
	
	let scores = score_runs (&runs, &allowed_cases, &allowed_versions, &allowed_machines);
	
	let mut cases: Vec <String> = {
		let cases = scores.values ().flat_map (|h| h.keys ());
		let hs: HashSet <String> = HashSet::from_iter (cases.map (|c| c.clone ()));
		Vec::from_iter (hs.iter ().map (|c| c.clone ()))
	};
	
	// List the versions in order in which they first appear,
	// assuming the input is chronological.
	
	let mut version_set: HashSet <_> = scores.keys ().collect ();
	let mut versions = Vec::with_capacity (version_set.len ());
	
	for run in &runs {
		if version_set.remove (&run.version_commit) {
			versions.push (run.version_commit.clone ());
		}
	}
	
	cases.sort_by_key (|case| format! ("{} {}", pretty_print_nick (&nicks.cases, case), case));
	
	let versions = versions;
	let cases = cases;
	
	for version in versions.iter () {
		let longest_case_nick_len = cases.iter ().filter_map (|case| {
			match scores [version].get (case) {
				Some (_) => Some (pretty_print_nick (&nicks.cases, case).len ()),
				_ => None
			}
		}).max ().unwrap ();
		
		let test_run_count: u32 = cases.iter ().filter_map (|case| {
			match scores [version].get (case) {
				Some (score) => Some (score.total),
				_ => None
			}
		}).sum ();
		
		let version_nick = pretty_print_nick (&nicks.versions, version);
		println! ("{} {} {} test runs", &version [0..8], version_nick, test_run_count);
		
		for case in cases.iter () {
			let score = match scores [version].get (case) {
				Some (score) => score,
				_ => continue,
			};
			let icon = if score.perfect () {
				' '
			}
			else {
				'x'
			};
			
			let case_nick = pretty_print_nick (&nicks.cases, case);
			
			println! ("  {} {} {}{} {}", 
				icon,
				&case [0..8], 
				case_nick,
				" ".repeat (longest_case_nick_len - case_nick.len ()),
				score
			);
		}
	}
}
