import ulid

class HeartbeatRequest:
	def __init__ (self, serial_number):
		self.Action = "vitals_heartbeat"
		self.SerialNumber = serial_number
		self.ConnectedPatches = []
		self.ScanResults = []
		self.ComputerType = "alert_camera"

# Not used

class HeartbeatResponse:
	def __init__ (self):
		self.BioSensors = []

class DataRequest:
	def __init__ (self, serial_number, patch_id, epoch_ts, patch_data):
		self.Action = "vitals_data"
		self.SerialNumber = serial_number
		self.RequestIdentifier = ulid.new ().str
		self.PatchId = patch_id
		self.TimeStamp = epoch_ts
		self.Data = patch_data

class PatchConnectionRequest:
	def __init__ (self, serial_number, patch_id, connected):
		self.Action = "vitals_patch_connection"
		self.SerialNumber = serial_number
		self.RequestIdentifier = ulid.new ().str
		self.PatchId = patch_id
		self.connected = connected
