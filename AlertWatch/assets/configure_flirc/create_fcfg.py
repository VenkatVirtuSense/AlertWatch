#!/usr/bin/env python3
# Don't use this - It doesn't generate the CRCs yet, so if you load these configs into a FLIRC,
# the FLIRC app might see it as corrupted and break it. It's just for documenting the fcfg
# format as code.
# Usage: ./create_fcfg.py > alert_combined.fcfg

import ctypes, os, sys

# Bindings are tuples of (NEC IR code, USB HID keyboard scan code)
# NEC IR codes can be ripped from other fcfg files using `od -t x1z`
# They don't seem to correspond to the values that we read in Alert itself

# The scan codes are here: https://gist.github.com/MightyPork/6da26e382a7ad91b5496ee55fdc73db2

key_bindings = [
	# The white VSTBalance remote Trish has
	
	# Start/Stop --> A --> N
	(b"\xc9\xce\x8c\xe2\x33", b"\x00\x04"),
	# Up arrow   --> B --> V
	(b"\xc9\xe0\x1c\x4e\x34", b"\x00\x05"),
	# Rewind     --> D --> R
	(b"\xc9\xce\x13\x17\x34", b"\x00\x07"),
	# OK         --> E --> C
	(b"\xc9\xe0\xa3\x82\x33", b"\x00\x08"),
	# Next       --> F --> X
	(b"\xc9\x72\x80\x12\x34", b"\x00\x09"),
	# Down arrow --> G --> S
	(b"\xc9\xe0\xe3\xb4\x33", b"\x00\x0a"),
	
	# Copied from `alert_remote_v2.fcfg`
	(b"\xc9\xbc\x5f\x25\x34", b"\x00\x0b"),
	(b"\xc9\xce\xef\x90\x34", b"\x00\x0c"),
	(b"\xc9\xbc\xe6\x59\x34", b"\x00\x0d"),
	(b"\xc9\xce\x76\xc5\x34", b"\x00\x0e"),
	(b"\xc9\xce\xb6\xf7\x82", b"\x00\x10"),
]

# Open stdout as binary

fp = os.fdopen (sys.stdout.fileno(), 'wb')

# Write "0xdeadbeef" header

fp.write (b"\xef\xbe\xad\xde")

# Write (probably) version number

fp.write ((1).to_bytes (4, byteorder = "little"))

# Write number of key bindings

fp.write (len (key_bindings).to_bytes (4, byteorder = "little"))

# Write unknown section

fp.write (b"\x01\x02\x03\x04\xff\xff\xff\xff\x0f\x00\x00\x00\x00\x00\x00\x00")

# Write key bindings

for key_binding in key_bindings:
	assert (len (key_binding [0]) == 5)
	assert (len (key_binding [1]) == 2)
	
	fp.write (key_binding [0])
	fp.write (b"\x00\x00\x00\x00\x00\x00\x00\x00\x01")
	fp.write (key_binding [1])
