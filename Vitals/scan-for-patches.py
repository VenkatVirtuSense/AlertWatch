#!/usr/bin/env python3

# They say you can write FORTRAN in any language.
# I wish I could write Rust in Python.

import time

from LSPatch import LSPatch

def on_discovery (bcast_data):
	print (bcast_data)

def on_data ():
	pass

def on_error ():
	pass

patch_controller = LSPatch (on_discovery, on_data, on_error)

time.sleep (3600)
