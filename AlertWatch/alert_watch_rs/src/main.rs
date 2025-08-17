use std::{
	convert::TryInto,
	env,
	fs::{
		self,
		File,
		OpenOptions,
	},
	io::{Read, Write},
	path,
	process::{
		self,
		Command,
	},
};

use chrono::prelude::*;

fn run_utility_command (args: &[String]) -> i32 {
	let cmd = &args [0];
	
	if cmd == "help" {
		println! ("Available commands:");
		
		for s in vec! [
			"debug-sqlite",
			"help",
		] {
			println! ("{}", s);
		}
	}
	else if cmd == "debug-sqlite" {
		let connection = sqlite3::Connection::open (":memory:").unwrap ();
	}
	
	0
}

#[derive (Default)]
struct LaunchOptions {
	crash_recovery: bool,
	just_crashed: bool,
}

fn parse_launch_options (args: &[String]) -> LaunchOptions {
	let mut launch_options = LaunchOptions::default ();
	
	for arg in args {
		if arg == "--crash-recovery" {
			launch_options.crash_recovery = true;
		}
		else if arg == "--just-crashed" {
			launch_options.just_crashed = true;
		}
	}
	
	launch_options
}

fn current_date_time () -> String {
	Local::now ().format ("%Y-%m-%d %H:%M:%S").to_string ()
}

struct Logger {
	filename: String,
}

impl Logger {
	pub fn new (filename: String) -> Self {
		let mut l = Logger {
			filename,
		};
		
		l.write_line ("");
		l.write_line ("    Logger created.");
		
		l
	}
	
	pub fn write_line (&mut self, s: &str) {
		let mut f = OpenOptions::new ()
		.create (true)
		.read (false)
		.append (true)
		.open (&self.filename)
		.unwrap ();
		
		f.write_all (format! ("{} {}\n", current_date_time (), s).as_bytes ()).unwrap ();
	}
}

fn get_build_id (exe_filename: &str) -> String {
	let output = Command::new ("bash")
		.arg ("-c")
		.arg (format! ("readelf -n {} | grep \"Build ID:\" | cut -b 5-", exe_filename))
		.output ()
		.expect ("Failed to execute command")
	;
	
	String::from_utf8 (output.stdout).unwrap ()
}

fn reconfigure () {
	unimplemented! ();
}

struct Watchdog {
	
}

impl Watchdog {
	pub fn get_actual_alert_version_name () -> String {
		if let Ok (version_symlink) = fs::read_link ("installed-version") {
			let version = version_symlink.components ().last ();
			if let Some (path::Component::Normal (version)) = version {
				version.to_str ().unwrap ().to_string ()
			}
			else {
				panic! ("Expected normal path component");
			}
		}
		else {
			"".to_string ()
		}
	}
}

fn string_from_file (filename: &str) -> String {
	let mut f = match File::open (filename) {
		Err (_) => return "".to_string (),
		Ok (x) => x,
	};
	
	let len = f.metadata ().unwrap ().len ().try_into ().unwrap ();
	let mut buf = vec! [0u8; len];
	f.read (&mut buf).unwrap ();
	
	String::from_utf8 (buf).unwrap ()
}

#[derive (Default)]
struct ConfigParseResult {
	valid: bool,
	complete: bool,
	errors: Vec <String>,
}

struct StringReadPair <'a> {
	key: &'static str,
	output: &'a mut String,
}

struct I32ReadPair <'a> {
	key: &'static str,
	output: &'a mut i32,
}

struct BoolReadPair <'a> {
	key: &'static str,
	output: &'a mut bool,
}

struct AllReadPairs <'a> {
	strings: Vec <StringReadPair <'a>>,
	i32s: Vec <I32ReadPair <'a>>,
	bools: Vec <BoolReadPair <'a>>,
}

#[derive (Default)]
struct WatchdogConfig {
	parse_result: ConfigParseResult,
	
	dynamic_settings_source: String,
	
	heartbeat_interval_alert_off: i32,
	
	always_on: bool,
}

impl WatchdogConfig {
	pub fn new (per_version: &str) -> Self {
		let mut x = Self::default ();
		x.parse_result = x.load_from_file (per_version);
		x
	}
	
	pub fn get_key_value_pairs (&mut self) -> AllReadPairs {
		AllReadPairs {
			strings: vec! [
				("dynamic_settings_source", &mut self.dynamic_settings_source),
			].into_iter ()
			.map (|(key, output)| StringReadPair { key, output })
			.collect (),
			i32s: vec! [
				("heartbeat_interval_alert_off", &mut self.heartbeat_interval_alert_off),
			].into_iter ()
			.map (|(key, output)| I32ReadPair { key, output })
			.collect (),
			bools: vec! [
				("always_on", &mut self.always_on),
			].into_iter ()
			.map (|(key, output)| BoolReadPair { key, output })
			.collect (),
		}
	}
	
	pub fn load_from_file (&mut self, filename: &str) -> ConfigParseResult {
		let mut rc = ConfigParseResult::default ();
		
		if filename.is_empty () {
			return rc;
		}
		
		let mut valid_so_far = true;
		let mut complete_so_far = true;
		
		let json_string = string_from_file (filename);
		
		if json_string.is_empty () {
			return rc;
		}
		
		let j = if let Ok (j) = serde_json::from_str (&json_string) {
			j
		}
		else {
			rc.errors.push ("JSON is invalid".to_string ());
			return rc;
		};
		
		match &j {
			serde_json::Value::Object (_) => (),
			_ => return rc,
		}
		
		let key_value_pairs = self.get_key_value_pairs ();
		
		// TODO
		
		rc.valid = valid_so_far;
		rc.complete = complete_so_far;
		rc
	}
}

fn run_alertwatch (args: &[String]) -> i32 {
	let launch_options = parse_launch_options (args);
	
	let mut l = Logger::new ("AlertWatch.log".to_string ());
	l.write_line ("");
	l.write_line ("Compiled for 'nuc'");
	l.write_line ("AlertWatch ~Rust edition~");
	l.write_line (&get_build_id (&args [0]));
	
	let versioned_dir = "installed-version/AlertWatch/configs";
	let config_versioned_fn = format! ("{}/versioned.json", versioned_dir);
	let config_local_fn = "watchdog-config-local.json";
	
	if fs::metadata (config_local_fn).is_err () {
		l.write_line ("Entering configuration mode.");
		println! ("Entering configuration mode.");
		
		reconfigure ();
		
		let relauncher = Command::new ("installed-version/AlertWatch/flip-and-relaunch.bash")
			.arg (Watchdog::get_actual_alert_version_name ())
			.spawn ();
		
		if relauncher.is_ok () {
			println! ("Relaunching with new config");
		}
		else {
			println! ("Error while relaunching");
		}
		return 0;
	}
	
	let config = WatchdogConfig::new (&config_versioned_fn);
	
	// TODO
	
	0
}

fn main () {
	let args = env::args ().collect::<Vec <_>> ();
	
	let rc = if args.len () >= 2 && ! args [1].starts_with ("--") {
		run_utility_command (&args)
	}
	else {
		run_alertwatch (&args)
	};
	
	process::exit (rc);
}
