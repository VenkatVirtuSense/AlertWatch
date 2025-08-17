#!/usr/bin/env python3

import flatbuffers
from socket import *
import os

from VirtuSense.AlertWatch.HeartbeatRequest import HeartbeatRequest

server_address = "./uds_socket"

try:
	os.unlink (server_address)
except OSError:
	if os.path.exists (server_address):
		raise

sock = socket (AF_UNIX, SOCK_SEQPACKET)

sock.bind (server_address)

sock.listen (1)

while True:
	conn, addr = sock.accept ()
	try:
		print ("Connection received")
		
		data = conn.recv (1024)
		print ("Received data")
		print (data)
		
		hb_req = HeartbeatRequest.GetRootAsHeartbeatRequest (data, 0)
		
		for i in range (0, hb_req.ScanResultsLength ()):
			print (hb_req.ScanResults (i))
			
		for i in range (0, hb_req.ConnectedPatchesLength ()):
			print (hb_req.ConnectedPatches (i))
	finally:
		conn.close ()
