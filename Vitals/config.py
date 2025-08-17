import json

def json_from_file (filename):
	f = open (filename, "r")
	return json.load (f)

class Config:
	"""Launch-time configuration for VitalWatch"""
	
	def __init__ (self):
		self.heartbeat_https_endpoint = "https://demo-notify.vstalert.com/actions/action"
		self.serial_number = "unconfigured"
	
	def load_from_json (self, j):
		"""Adds another config layer, mutating self in-place, similar to the
		AlertWatch config layering system. VirtuAlert's layering is upside-down
		relative to these."""
		
		self.heartbeat_https_endpoint = j.get ("heartbeat_https_endpoint", self.heartbeat_https_endpoint)
		self.serial_number = j.get ("serial_number", self.serial_number)
	
	def load_from_json_file (self, filename):
		self.load_from_json (json_from_file (filename))
