#!/usr/bin/env lua5.3

-- Use: lua5.3 setup-wifi-hotspot.lua <ssid> <password>
-- Intended to be called from AlertWatch for the biosensor patches

local ssid = arg [1]
local password = arg [2]

if not ssid or not password then
	print "Use: lua5.3 setup-wifi-hotspot.lua <ssid> <password>"
	os.exit (1)
end

local function exec (fmt, ...)
	return os.execute (string.format (fmt, ...))
end

local name = "AlertWatch Hotspot LH3WNLV"

exec ('nmcli c delete "%s" 2> /dev/null', name)

exec ('nmcli c add type wifi ifname wlan0 con-name "%s" autoconnect yes ssid "%s"', name, ssid)
exec ('nmcli c modify "%s" 802-11-wireless.mode ap 802-11-wireless.band bg ipv4.method shared', name)
-- exec ('nmcli c modify "%s" wifi-sec.key-mgmt wpa-psk wifi-sec.psk "%s"', name, password)
exec ('nmcli c up "%s"', name)
