use std::io::Read;
use std::os::unix::net::{UnixStream, UnixListener};

fn main () {
	let listener = UnixListener::bind ("./uds_vitals").unwrap ();
	
	match listener.incoming ().next () {
		None => (),
		Some (stream) => {
			let mut stream = stream.unwrap ();
			
			let mut buffer = vec![0u8; 1024];
			
			let bytes_read = stream.read (&mut buffer).unwrap ();
			
			let bytes = &buffer [..bytes_read];
			let s: &str = std::str::from_utf8 (bytes).unwrap ();
			
			println! ("{}", s);
		},
	}
}
