#!/usr/bin/env python3

import flatbuffers
from socket import * 
import sys

import VirtuSense.AlertWatch.HeartbeatRequest as HeartbeatRequest

def list_to_fb_vec (builder, l, start_func):
	offsets = []
	
	for x in l:
		offsets.append (builder.CreateString (x))
	
	start_func (builder, len (l))
	
	for i in range (0, len (l)):
		builder.PrependUOffsetTRelative (offsets [len (l) - i - 1])
	
	return builder.EndVector (len (l))

def create_heartbeat_request (connected_patches, scan_results):
	builder = flatbuffers.Builder (1024)
	
	connected_patches_vec = list_to_fb_vec (builder, connected_patches, HeartbeatRequest.HeartbeatRequestStartConnectedPatchesVector)
	scan_results_vec = list_to_fb_vec (builder, scan_results, HeartbeatRequest.HeartbeatRequestStartScanResultsVector)
	
	HeartbeatRequest.HeartbeatRequestStart (builder)
	HeartbeatRequest.HeartbeatRequestAddConnectedPatches (builder, connected_patches_vec)
	HeartbeatRequest.HeartbeatRequestAddScanResults (builder, scan_results_vec)
	hb_req = HeartbeatRequest.HeartbeatRequestEnd (builder)

	builder.Finish (hb_req)
	return builder.Output ()

buf = create_heartbeat_request (["BEECAFE"], ["DEADCAFE", "VIRTUAL0"])

print (buf)

sock = socket (AF_UNIX, SOCK_SEQPACKET)

server_address = "./uds_socket"

print ("Connecting...")

sock.connect (server_address)

sock.sendall (buf)
