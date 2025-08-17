#!/usr/bin/env lua5.3
-- Use: lua wifi-control-rod.lua <ssid> <password> <timer>
-- Intended to be called repeatedly with different WiFi addresses
-- Once we return 0, stop calling us - The WiFi is connected

local ssid = arg [1]
local password = arg [2]
local timer = arg [3] or 60

if not ssid or not password then
	print "Need SSID and password"
	os.exit (1)
end

local end_time = os.time () + timer

while true do
	local remaining = end_time - os.time ()
	
	if remaining >= 0 then
		print (("%i"):format (remaining))
		if not os.execute "sleep 1" then
			os.exit (1)
		end
	else
		break
	end
end

local function exec (fmt, ...)
	return os.execute (string.format (fmt, ...))
end

local name = "AlertWatch Wifi YCIUPORX"

local function bash_escape (s)
	return s:gsub ("'", "'\\''")
end

if true then
	-- Don't care if this fails
	exec ('nmcli c delete "%s" 2> /dev/null', name)
	
	-- Thank you to Pocokman on Stack Overflow
	exec ("nmcli c add type wifi con-name '%s' ifname wlan0 ssid '%s'", name, bash_escape (ssid))
	exec ('nmcli c modify "%s" wifi-sec.key-mgmt wpa-psk', name)
	exec ("nmcli c modify '%s' wifi-sec.psk '%s'", name, bash_escape (password))
	exec ('nmcli c up "%s"', name)
	
	-- nmcli's return code is not passed for some reason, so just consider it 
	-- an error and let the caller check again.
	os.exit (1)
else
	print "Wifi already connected"
	os.exit (0)
end
