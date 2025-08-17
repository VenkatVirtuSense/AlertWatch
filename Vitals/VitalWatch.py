#!/usr/bin/env python3

import json
import sys
import time
from threading import Condition, Lock

import pycurl
import LSPatch

from pylib.Sensor_Proc.sensor_proc import SensorProc

from config import Config
from interval_timer import *
from network_protocol import *

class Timer:
	def __init__ (self):
		self.start_time = time.monotonic ()
		self.duration_ms = None
	
	def stop (self, message):
		self.duration_ms = (time.monotonic () - self.start_time) * 1000
		if self.duration_ms >= 16:
			print (message + " " + str (self.duration_ms))

with open ("pylib/Sensor_Proc/Config.json") as f:
	sensor_proc_config = json.loads (f.read ())

# Because LSPatch uses threads it shouldn't be using, we have to synchronize
# with the main thread

main_lock = Lock ()

# The worker threads have to be able to wake the main thread to do network stuff

network_cv = Condition (main_lock)

USE_VIRTUAL_BIOSENSOR = False
MAX_IN_FLIGHT_REQUESTS = 10

# I don't fully understand this, but the pycurl example says it matters -- Trisha

# We should ignore SIGPIPE when using pycurl.NOSIGNAL - see
# the libcurl tutorial for more info.
try:
    import signal
    from signal import SIGPIPE, SIG_IGN
except ImportError:
    pass
else:
    signal.signal(SIGPIPE, SIG_IGN)

working_dir = "/home/ubuntu/VirtuSense/VirtuAlert"

def load_api_key (endpoint_url):
	try:
		f = open (working_dir + "/rotating-config-key.json", "r")
		j = json.load (f)
		servers = j ["servers"]
		return servers.get (endpoint_url, {"key": "deadcafe"}) ["key"]
	except:
		return "deadcafe"

cfg = Config ()
cfg.load_from_json_file (working_dir + "/watchdog-config.json")
cfg.load_from_json_file (working_dir + "/watchdog-config-local.json")

api_key = load_api_key (cfg.heartbeat_https_endpoint)
print (api_key)

# Make a curl multi and some handles

heartbeat_response_buffer = bytearray ()

curl_multi = pycurl.CurlMulti ()
heartbeat_handle = pycurl.Curl ()

heartbeat_in_flight = False

headers = [ 
	"content-type: application/json",
	"X-ApiKey: " + api_key
]

def post_json (handle, body):
	handle.setopt (pycurl.POST, 1)
	handle.setopt (pycurl.URL, cfg.heartbeat_https_endpoint)
	handle.setopt (pycurl.POSTFIELDSIZE, len (body))
	handle.setopt (pycurl.COPYPOSTFIELDS, body)
	handle.setopt (pycurl.SSLVERSION, pycurl.SSLVERSION_TLSv1_2)
	handle.setopt (pycurl.HTTPHEADER, headers)
	handle.setopt (pycurl.CONNECTTIMEOUT, 15)
	handle.setopt (pycurl.TIMEOUT, 30)
	handle.setopt (pycurl.NOSIGNAL, 1)
	
	curl_multi.add_handle (handle)

now = time.monotonic ()

heartbeat_interval = IntervalTimer (2.0, now)
resend_interval = IntervalTimer (0.2, now)

patch_set = set ()

V_BAT_LOW_THRESHOLD_MV = 2600

# old and new can each be None
# A change from float to None or back is interesting

def floats_differ (old, new, percent_thresh):
	if old is None and new is None:
		return False
	
	if old is None or new is None:
		return True
	
	min_value = old * (100.0 - percent_thresh) / 100.0
	max_value = old * (100.0 + percent_thresh) / 100.0
	
	if new <= min_value or new >= max_value:
		return True
	else:
		return False

class VirtualBiosensor:
	def __init__ (self, patch_id, now):
		self.patch_id = patch_id
		self.connected = False
		self.just_connected = False
		self.data_interval = IntervalTimer (5.0, now)

class Biosensor:
	def __init__ (self, true_name, now):
		self.true_name = true_name
		self.uninteresting_interval = IntervalTimer (20.0, now)
		self.last_seen = now
		self.last_data_was_interesting = True
		self.last_sent_data = None
		self.sp = None
	
	def on_processed_json (self, now, json):
		#print (str (json))
		
		if self.sp is not None:
			processed_data = self.sp.sensor_proc ({
				"SensorData": json
			})
			print ("HR: " + str (processed_data ["HR"]))
		
		true_name = bytes.decode (bytes (json ["PatchId"]), "ascii")
		
		if true_name != self.true_name:
			print (true_name + " != " + self.true_name)
		assert (true_name == self.true_name)
		
		data = {
			"battery_level": "good",
		}
		
		battery_voltage = json ["vBat"]
		if battery_voltage <= V_BAT_LOW_THRESHOLD_MV:
			data ["battery_level"] = "low"
		
		data ["any_leads_off"] = json ["LeadStatus"] != 0
		data ["heart_rate"] = 0.0 # json ["HR"][0]
		data ["timestamp"] = json ["TsECG"]
		
		self.on_processed_data (now, data)
	
	def on_processed_data (self, now, data):
		self.last_seen = now
		
		interesting_by_itself = False
		
		if self.last_sent_data is None:
			interesting_by_itself = True
		else:
			interesting_by_itself |= floats_differ (self.last_sent_data ["heart_rate"], data ["heart_rate"], 0.0)
			#interesting_by_itself |= floats_differ (self.last_sent_data ["temperature"], data ["temperature"], 0.0)
			#interesting_by_itself |= floats_differ (self.last_sent_data ["respiratory_rate"], data ["respiratory_rate"], 0.0)
		
		uninteresting_elapsed = self.uninteresting_interval.tick (now)
		
		data_is_interesting = interesting_by_itself or uninteresting_elapsed
		data_is_interesting |= self.last_data_was_interesting
		
		self.last_data_was_interesting = interesting_by_itself
		
		if not data_is_interesting:
			return
		
		if not uninteresting_elapsed:
			self.uninteresting_interval.reset (now)
		
		req = DataRequest (cfg.serial_number, patch_id_from_true_name (self.true_name), data ["timestamp"], data)
		self.last_sent_data = data
		send_at_least_once (req)
		
		self.connected = True

virtual_biosensors = [
	VirtualBiosensor ("VIRTUAL0", now),
	VirtualBiosensor ("VIRTUAL1", now)
]

resend_stack = list ()
in_flight_requests = set ()
in_flight_handles = set ()

def request_acknowledged (req_id):
	for i in reversed (range (0, len (resend_stack))):
		if resend_stack [i].RequestIdentifier == req_id:
			del resend_stack [i]
			# print ("Request acknowledged. Resend stack: " + str (len (resend_stack)))
			break

def in_flight_request_completed (req_id):
	in_flight_requests.remove (req_id)

# These functions have bad names. Don't use this one. Use send_at_least_once

def send_alo_once (req):
	handle = pycurl.Curl ()
	handle.setopt (pycurl.WRITEFUNCTION, lambda _: None)
	handle.RequestIdentifier = req.RequestIdentifier
	
	in_flight_requests.add (req.RequestIdentifier)
	#print ("In-flight request added, total: " + str (len (in_flight_requests)))
	
	req_body = json.dumps (req.__dict__)
	#print ("> " + req_body)
	post_json (handle, req_body)
	in_flight_handles.add (handle)

def send_from_resend_stack ():
	if len (resend_stack) == 0:
		return
	
	if len (in_flight_requests) >= MAX_IN_FLIGHT_REQUESTS:
		return
	
	for req in reversed (resend_stack):
		if req.RequestIdentifier in in_flight_requests:
			pass
		else:
			send_alo_once (req)
			break

def send_at_least_once (req):
	resend_stack.append (req)
	
	if len (resend_stack) > 20:
		print ("Resend stack is big: " + str (len (resend_stack)))
	
	#print ("Sending ALO, stack: " + str (len (resend_stack)))
	
	stack_limit = 1000 * 1000
	stack_remove_size = 100 * 1000
	
	if len (resend_stack) >= stack_limit:
		# TODO: Test this?
		del resend_stack [0:stack_remove_size]
	
	send_from_resend_stack ()

def patch_id_from_true_name (true_name):
	patch_id = true_name
	
	# Trim off NUL that appears at the end of the PatchID
	if true_name [-1] == '\x00':
		patch_id = true_name [0:-1]
	
	return patch_id

def on_discovery_cb (data):
	# print (str (data))
	
	true_name = data ["PatchInfo"]["PatchId"]
	now = time.monotonic ()
	
	patch_id = patch_id_from_true_name (true_name)
	
	main_lock.acquire ()
	
	if patch_id in scan_results:
		# Update
		
		result = scan_results [patch_id]
		result ["timestamp"] = now
		result ["discovery_packet"] = data
	else:
		# New 
		
		scan_results [patch_id] = {
			"timestamp": now,
			"discovery_packet": data,
			"connected": False,
			"true_name": true_name,
		}
	
	main_lock.release ()
	#print ("Discovery from " + patch_id + " " + str (now))

def on_data_cb (data):
	#print (str (data))
	
	now = time.monotonic ()
	sensor_data = data ["SensorData"]
	true_name = bytes.decode (bytes (sensor_data ["PatchId"]), "ascii")
	patch_id = patch_id_from_true_name (true_name)
	
	main_lock.acquire ()
	
	if patch_id not in sensor_filters:
		sensor_filters [patch_id] = Biosensor (true_name, now)
		
		req = PatchConnectionRequest (cfg.serial_number, patch_id, True)
		send_at_least_once (req)
	
	sensor_filter = sensor_filters [patch_id]
	
	if patch_id in scan_results:
		result = scan_results [patch_id]
		
		if not result ["connected"]:
			disc = result ["discovery_packet"]
			
			config = {}
			config ["ConfigurationParams"] = sensor_proc_config ["ConfigurationParams"]
			config ["SensorCalibration"] = disc ["SensorCalibration"]
			config ["ConfigurePatch"] = disc ["ConfigurePatch"]
			config ["Capability"] = disc ["Capability"]
			
			sensor_filter.sp = SensorProc (config)
			print ("Created SensorProc")
		
		result ["timestamp"] = now
		result ["connected"] = True
		
		sensor_filter.on_processed_json (now, sensor_data)
		
		#print ("Data from " + patch_id)
	else:
		#print ("Data from unscanned biosensor")
		pass
	
	main_lock.release ()

def on_error_cb ():
	print ("on_error_cb")

life_signals = LSPatch.LSPatch (on_discovery_cb, on_data_cb, on_error_cb)

def handle_heartbeat_response (response):
	#print ("< " + str (response))
	
	patch_list = response ["BioSensors"]
	
	# We only support 1 physical patch for now. The virtual ones should go
	# after it, if we need to use both physical and virtual
	
	if len (patch_list) >= 1:
		patch_id = patch_list [0]
		
		if patch_id in scan_results:
			result = scan_results [patch_id]
			
			if not result ["connected"]:
				print ("Connecting to " + patch_id + "...")
				life_signals.select (result ["true_name"])
				life_signals.start ()
		else:
			print ("Can't connect to " + patch_id)
	else:
		print ("Trying to stop...")
		if not life_signals.stopAcquisition ():
			print ("Could not stop acquisition")
		#print ("Trying to turn off...")
		if not life_signals.turnOff (False):
			print ("Could not turn off")
		print ("Tried to turn off")
	
	if USE_VIRTUAL_BIOSENSOR:
		patch_set = set (patch_list)
		
		for biosensor in virtual_biosensors:
			should_connect = biosensor.patch_id in patch_set
			if should_connect and not biosensor.connected:
				biosensor.just_connected = True
				now = time.monotonic ()
				biosensor.data_interval.reset_to_now (now)
				
				# Connected event is not sent here, it's sent on first data
				# or something.
			elif biosensor.connected and not should_connect:
				req = PatchConnectionRequest (cfg.serial_number, biosensor.patch_id, False)
				send_at_least_once (req)
				pass
			
			biosensor.connected = should_connect



scan_results = {}
sensor_filters = {}

while True:
	now = time.monotonic ()
	
	main_lock.acquire ()
	
	# Resend if we need to
	if resend_interval.tick (now) and len (resend_stack) > 0:
		send_from_resend_stack ()
	
	# If there is no heartbeat in flight, start one
	if not heartbeat_in_flight and heartbeat_interval.tick (now):
		req = HeartbeatRequest (cfg.serial_number)
		req.ScanResults = []
		req.ConnectedPatches = []
		
		if USE_VIRTUAL_BIOSENSOR:
			for biosensor in virtual_biosensors:
				patch_id = biosensor.patch_id
				
				if biosensor.connected:
					req.ConnectedPatches.append (patch_id)
				else:
					req.ScanResults.append (patch_id)
		
		timed_out_scans = []
		
		for (patch_id, biosensor) in scan_results.items ():
			if now - biosensor ["timestamp"] <= 60:
				if biosensor ["connected"]:
					req.ConnectedPatches.append (patch_id)
				else:
					req.ScanResults.append (patch_id)
			else:
				timed_out_scans.append (patch_id)
		
		for patch_id in timed_out_scans:
			del scan_results [patch_id]
		
		req_body = json.dumps (req.__dict__)
		#print ("> " + req_body)
		
		heartbeat_response_buffer = bytearray ()
		heartbeat_handle.setopt (pycurl.WRITEFUNCTION, heartbeat_response_buffer.extend)
		post_json (heartbeat_handle, req_body)
		heartbeat_in_flight = True
	
	# Doing a linear scan to see which biosensors need service like this 
	# probably means the event loops takes O (n) time with the number of 
	# timers running. This is bad design, but n is small so I'll leave it for now.
	
	for biosensor in virtual_biosensors:
		if biosensor.connected:
			if biosensor.data_interval.tick (now):
				if biosensor.just_connected:
					biosensor.just_connected = False
					req = PatchConnectionRequest (cfg.serial_number, biosensor.patch_id, True)
					send_at_least_once (req)
				
				req = DataRequest (cfg.serial_number, biosensor.patch_id, 1592843420000, {"any_leads_off": False, "battery_level": "good", "heart_rate": 90.0})
				
				send_at_least_once (req)
	
	# Run the internal curl state machine
	while True:
		ret, num_handles = curl_multi.perform ()
		if ret != pycurl.E_CALL_MULTI_PERFORM:
			break
	
	# Check for curl objects which have terminated
	while True:
		num_q, ok_list, err_list = curl_multi.info_read ()
		for c in ok_list:
			curl_multi.remove_handle (c)
			
			if c == heartbeat_handle:
				heartbeat_in_flight = False
				
				response = None
				
				try:
					response = json.loads (heartbeat_response_buffer.decode ("utf8"))
				except:
					pass
				
				if response is not None:
					handle_heartbeat_response (response)
			else:
				in_flight_handles.remove (c)
				in_flight_request_completed (c.RequestIdentifier)
				
				code = c.getinfo (c.RESPONSE_CODE)
				
				if code == 409:
					request_acknowledged (c.RequestIdentifier)
				elif code != 200:
					print ("response code: " + str (code))
				else:
					request_acknowledged (c.RequestIdentifier)
		
		for c, errno, errmsg in err_list:
			print ("Failed")
			curl_multi.remove_handle (c)
			
			if c == heartbeat_handle:
				heartbeat_in_flight = False
			else:
				in_flight_handles.remove (c)
				in_flight_request_completed (c.RequestIdentifier)
		if num_q == 0:
			break
	
	# Wait on network activity or timers
	
	# If nothing is happening, sleep for 0.4 seconds, which is the typical
	# data interval for a physical biosensor
	
	next_tick = now + 0.4
	
	# Otherwise, sleep until the next timer that needs to wake us up
	
	if not heartbeat_in_flight:
		next_tick = heartbeat_interval.min_time (next_tick)
	
	if len (resend_stack) > 0:
		next_tick = resend_interval.min_time (next_tick)
	
	for biosensor in virtual_biosensors:
		if biosensor.connected:
			next_tick = biosensor.data_interval.min_time (next_tick)
	
	main_lock.release ()
	
	# But don't sleep for negative time
	
	next_tick = max (next_tick, now)
	
	ret = curl_multi.select (next_tick - now)
	if ret == 0:
		# print ("Sleeping... " + str (sleep_time))
		time.sleep (next_tick - now)
