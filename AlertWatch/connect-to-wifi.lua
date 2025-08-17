#!/usr/bin/env lua5.3
-- Use: lua connect-to-wifi.lua <ssid> <password>
-- Intended to be called repeatedly with different WiFi addresses
-- Once we return 0, stop calling us - The WiFi is connected

local ssid = arg [1]
local password = arg [2]

if not ssid or not password then
	print "Need SSID and password"
	os.exit (1)
end

local function check_need_to_connect ()
	local status_p = io.popen ("nmcli d status")
	for line in status_p:lines () do
		if line:match "wifi" then
			if line:match " connected" then
				return false
			end
		else
			-- Not the wifi line, ignore
		end
	end
	
	return true
end

local function exec (fmt, ...)
	return os.execute (string.format (fmt, ...))
end

-- Add a design-time random suffix for good luck - Who else
-- is going to ever use "aem66px", right?
local name = "AlertWatch Wifi aem66px"

-- I haven't tested this with single quotes in the password,
-- but it does work with dollar signs (because I switched to
-- single quotes, which bash doesn't do substitution on)

local function bash_escape (s)
	return s:gsub ("'", "'\\''")
end

if check_need_to_connect () then
	-- Don't care if this fails
	exec ('nmcli c delete "%s" 2> /dev/null', name)
	
	-- Thank you to Pocokman on Stack Overflow
	exec ("nmcli c add type wifi con-name '%s' ifname wlan0 ssid '%s'", name, bash_escape (ssid))
	exec ("nmcli c modify '%s' wifi-sec.key-mgmt wpa-psk", name)
	exec ("nmcli c modify '%s' wifi-sec.psk '%s'", name, bash_escape (password))
	exec ("nmcli c up '%s'", name)
	
	-- nmcli's return code is not passed for some reason, so just consider it 
	-- an error and let the caller check again.
	os.exit (1)
else
	print "Wifi already connected"
	os.exit (0)
end
