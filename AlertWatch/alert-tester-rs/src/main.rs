use std::fs::File;
use std::io::Read;
use std::os::unix::fs;
use std::path::{Path, PathBuf};

use crypto_hash::{Algorithm, hex_digest};
use serde::Deserialize;
use subprocess::{Popen, PopenConfig};

#[derive(Deserialize)]
struct Branch {
	commitish: String,
	nickname: String,
	cli_version: String,
}

#[derive(Deserialize)]
struct TestCaseHash {
	hash: String,
	nickname: String,
}

#[derive(Deserialize)]
struct EndlessConfig {
	cases: Vec<TestCaseHash>,
	branches: Vec<Branch>,
}

#[derive (Deserialize)]
struct FileNameAndHash {
	name: String,
	sha256: String,
}

#[derive (Deserialize)]
struct TestInputs {
	alert_package: FileNameAndHash,
	oni: FileNameAndHash,
	numpad: FileNameAndHash,
	dynamic_settings: FileNameAndHash,
	local_settings: FileNameAndHash,
}

#[derive (Deserialize)]
struct TestOutputs {
	timing_log: FileNameAndHash,
	curl_log: FileNameAndHash,
}

#[derive (Deserialize)]
struct TestCase {
	comment: String,
	inputs: TestInputs,
	outputs: TestOutputs,
	time_ms: i64,
}

fn rev_parse (branch: &str) -> String {
	//println! ("rev_parse branch {}", branch);
	
	let mut p = subprocess::Exec::cmd ("git")
		.arg ("rev-parse")
		.arg (branch)
		.cwd ("/home/ubuntu/eclipse-workspace/VirtuAlertOrbbec")
		.stdout (subprocess::Redirection::Pipe)
	.detached().popen().unwrap ();
	
	p.wait_timeout (std::time::Duration::from_millis (60 * 1000))
	.unwrap ();
	
	let (stdout, _) = p.communicate (None).unwrap ();
	
	stdout.unwrap ().trim ().to_owned ()
}

fn string_from_file <P> (path: P) -> Option <String>
where P: AsRef <Path>
{
	let mut f = File::open (path).ok()?;
	let mut v = Vec::new();
	f.read_to_end(&mut v).ok()?;
	
	let s = String::from_utf8(v).ok()?;
	
	Some (s)
}

fn get_hash_of_bytes (bytes: &[u8]) -> String {
	hex_digest (Algorithm::SHA256, bytes)
}

fn load_config() -> Option<EndlessConfig> {
	let s = string_from_file ("/media/ubuntu/VST_SD/tester-daemon/endless-config.json")?;
	
	let config = serde_json::from_str(&s).ok()?;
	
	Some(config)
}

enum HashRepoType {
	Inputs,
	Oni,
	Outputs,
	TestCases,
}

fn get_hash_repo_path (
	mut hash_repo_root: PathBuf, 
	repo_type: HashRepoType,
	prefix: &str
) -> Option <PathBuf>
{
	if prefix.len () < 8 {
		panic! ("Hash must be at least 8 characters");
	}
	
	hash_repo_root.push (match repo_type {
		HashRepoType::Inputs => "inputs",
		HashRepoType::Oni => "oni",
		HashRepoType::Outputs => "outputs",
		HashRepoType::TestCases => "test-cases",
	});
	
	hash_repo_root.push (&prefix [0..2]);
	
	//std::fs::DirBuilder::new ().recursive (true).create (&path);
	
	let mut result = None;
	
	//println! ("get_hash_repo_path {:?}", &hash_repo_root);
	
	for entry in std::fs::read_dir (&hash_repo_root).unwrap () {
		let entry = entry.unwrap ();
		let os_name = entry.file_name ();
		let name = os_name.to_str ().unwrap ();
		
		if &name [0..prefix.len ()] != prefix {
			continue;
		}
		
		match result {
			None => result = Some (name.to_owned ()),
			Some (_) => panic! ("Ambiguous hash prefix"),
		}
	}
	
	result.map (|name| {
		hash_repo_root.push (name);
		hash_repo_root
	})
}

fn use_hash_repo (fnah: &mut FileNameAndHash, hash_repo_root: PathBuf, repo_type: HashRepoType)
{
	fnah.name = get_hash_repo_path (hash_repo_root, repo_type, &fnah.sha256).unwrap ().to_str ().unwrap ().to_owned ();
}

fn get_string_hash_of_file <P> (filename: P) -> String
where P: AsRef <Path>
{
	get_hash_of_bytes (string_from_file (filename).unwrap ().as_bytes ())
}

fn rehash (fnah: &mut FileNameAndHash) {
	fnah.sha256 = get_string_hash_of_file (&fnah.name);
}

fn run_virtualert (
	tester_root: PathBuf,
	test_case: &TestCase
) {
	println! ("Entered run_virtualert");
	
	let mut working_dir = tester_root.clone ();
	working_dir.push ("VirtuAlertTesting");
	
	let mut make_dir_proc = subprocess::Exec::cmd ("make-testing-dir.bash")
		.arg (&working_dir)
	.detached().popen().unwrap ();
	
	make_dir_proc.wait_timeout (std::time::Duration::from_millis (30 * 1000))
	.unwrap ();
	
	println! ("Ran make-testing-dir.bash");
	
	let mut unpack_process = subprocess::Exec::cmd ("tar")
		.arg ("--delay-directory-restore")
		.arg ("-xf")
		.arg (&test_case.inputs.alert_package.name)
	.detached ().popen ().unwrap ();
	
	unpack_process.wait_timeout (std::time::Duration::from_millis (60 * 1000))
	.unwrap ();
	
	println! ("Ran unpack process");
	
	let mut versions = working_dir.clone ();
	versions.push ("versions");
	
	let entries: Vec <_> = std::fs::read_dir (&versions).unwrap ().collect ();
	
	assert_eq! (entries.len (), 1);
	
	let entry = entries [0].as_ref ().unwrap ();
	let os_name = entry.file_name ();
	let name = os_name.to_str ().unwrap ();
	
	let mut src = versions.clone ();
	src.push (os_name);
	
	let mut dest = working_dir.clone ();
	dest.push ("installed-version");
	
	fs::symlink (src, dest).unwrap ();
	
	let mut src = working_dir.clone ();
	src.push ("installed-version");
	src.push ("Alert");
	src.push ("VsAlertSettings.xml");
	
	let mut dest = working_dir.clone ();
	dest.push ("VsAlertSettings.xml");
	
	fs::symlink (src, dest).unwrap ();
	
	let mut virtu_alert_binary = working_dir.clone ();
	virtu_alert_binary.push ("installed-version");
	virtu_alert_binary.push ("Alert");
	virtu_alert_binary.push ("VirtuAlertOrbbec");
	
	let args = vec! [
		"--oni-input",
		&test_case.inputs.oni.name,
		"--numpad-input",
		&test_case.inputs.numpad.name,
		"--curl-output",
		"curl-output.txt",
		"--timing-output",
		"timing-output.txt",
	];
	
	let alert_depends = PathBuf::from ("installed-version/Alert/alert_dependencies");
	
	let ld_library_path: Vec <_> = [
		"opencv_3.4.7/lib",
		"opencv_3.1.0_withOpenMP/lib",
		"OpenNI-Linux-Arm-2.3/Redist",
	].iter ().map (|p| {
		let mut full_path = alert_depends.clone ();
		full_path.push (p);
		full_path.to_str ().unwrap ().to_owned ()
	}).collect ();
	
	let ld_library_path = ld_library_path.join (":");
	
	let mut alert_process = subprocess::Exec::cmd (virtu_alert_binary)
		.cwd (working_dir)
		.env ("LD_LIBRARY_PATH", ld_library_path)
		.env ("DISPLAY", ":0")
		.args (&args)
	.detached ().popen ().unwrap ();
	
	alert_process.wait_timeout (std::time::Duration::from_secs (3600))
	.unwrap ();
	
	// TODO: Collect results and do other useful stuff
}

fn run_test_and_evaluate (
	tester_root: PathBuf,
	use_test_case_hash: &str,
	virtu_alert_commit: &str
)
{
	let mut hash_repo_root = tester_root.clone ();
	hash_repo_root.push ("hash-repo");
	
	let test_case_input_fn = get_hash_repo_path (
		hash_repo_root.clone (),
		HashRepoType::TestCases,
		use_test_case_hash
	).unwrap ();
	
	let input_test_case_s = string_from_file (&test_case_input_fn).unwrap ();
	
	let input_test_case_hash = get_hash_of_bytes (input_test_case_s.as_bytes ());
	
	if &input_test_case_hash [0..use_test_case_hash.len ()] != use_test_case_hash {
		println! ("Hash failed: {:?}", test_case_input_fn);
		return;
	}
	
	let mut test_case_input: TestCase = serde_json::from_str (&input_test_case_s).unwrap ();
	
	{
		let inputs = &mut test_case_input.inputs;
		
		use_hash_repo (&mut inputs.oni, hash_repo_root.clone (), HashRepoType::Oni);
		use_hash_repo (&mut inputs.numpad, hash_repo_root.clone (), HashRepoType::Inputs);
		use_hash_repo (&mut inputs.dynamic_settings, hash_repo_root.clone (), HashRepoType::Inputs);
		use_hash_repo (&mut inputs.local_settings, hash_repo_root.clone (), HashRepoType::Inputs);
	}
	
	{
		let outputs = &mut test_case_input.outputs;
		
		use_hash_repo (&mut outputs.curl_log, hash_repo_root.clone (), HashRepoType::Outputs);
		use_hash_repo (&mut outputs.timing_log, hash_repo_root.clone (), HashRepoType::Outputs);
	}
	
	println! ("Case {}", &input_test_case_hash [0..16]);
	
	// TODO: Verify input / output hashes
	

	let commit = rev_parse (virtu_alert_commit);
	
	let mut pkg_folder = tester_root.clone ();
	pkg_folder.push ("temp-packages");
	pkg_folder.push (&commit);
	
	let version_name = format! ("YNK32IYDGSMDA-{}", &commit);
	
	let mut make_release_proc = subprocess::Exec::cmd ("/home/ubuntu/VirtuSense/alert-watch-qt/AlertWatch/make-release-4.bash")
		.arg ("HEAD")
		.arg (commit)
		.arg (&version_name)
		.arg (&pkg_folder)
		.stdout (subprocess::NullFile)
	.detached().popen().unwrap ();
	
	make_release_proc.wait_timeout (std::time::Duration::from_millis (1800 * 1000))
	.unwrap ();
	
	println! ("make-release finished");
	
	let alert_package = &mut test_case_input.inputs.alert_package;
	
	let mut filename = pkg_folder.clone ();
	filename.push (format! ("VirtuAlert-{}.tar.gz", version_name));
	
	alert_package.name = filename.to_str ().unwrap ().to_owned ();
	rehash (alert_package);
	
	// TODO: Use current date here
	
	let mut temp_dir = tester_root.clone ();
	temp_dir.push ("temp");
	temp_dir.push ("YNK32IYDGSMDA");
	
	std::fs::DirBuilder::new ().recursive (true).create (&temp_dir).unwrap ();
	
	run_virtualert (
		tester_root,
		&test_case_input
	);
	
	// TODO: Print logs
}

fn run_test_case (
	tester_root: PathBuf, 
	machine_id: &str, 
	test_case: &TestCaseHash, 
	branch: &Branch
) {
	let version = rev_parse (&branch.commitish);
	
	run_test_and_evaluate (tester_root, &test_case.hash, &branch.commitish);
}

fn test_branch <'a, I, P> (tester_root: P, machine_id: &str, cases: I, branch: &Branch)
where
	I: Iterator <Item = &'a TestCaseHash>,
	P: AsRef <Path>
{
	let tester_root: &Path = tester_root.as_ref ();
	
	for test_case in cases {
		run_test_case (tester_root.to_owned (), machine_id, test_case, branch);
	}
}

fn main() {
	let config = load_config().unwrap();
	
	for branch in config.branches.iter() {
		println!("VirtuAlert {} ({})", branch.commitish, branch.nickname);
		println!("Begin branch...");
		
		test_branch (
			"/media/ubuntu/VST_SD/tester-daemon", "bogus-machine-id", 
			config.cases.iter (), branch
		);
	}
}
