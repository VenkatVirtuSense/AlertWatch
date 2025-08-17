#!/usr/bin/env lua5.3
-- Usage: disable-numpads.lua
-- Disables all USB numpads so X11 doesn't use them

-- 2019 06Jun 17, numpad handling is back. Turns out
-- it was a hardware issue, and the software issues
-- without numpad handling are even worse.

--os.exit (0)

local xinput = io.popen "xinput list"

local regexes = {
	"HID 04d9:1203.*slave  keyboard",
	--"MOSART Semi%. 2%.4G Keyboard Mouse.*slave  keyboard",
	--"Bluetooth 3.0 Keyboard",
	
	-- FLIRC
	"flirc.tv flirc.*slave  pointer",
	
	-- FLIRC on NUC
	"flirc.tv flirc Keyboard",
}

local dry_run = false
local disabled_any = false

for line in xinput:lines () do
	for _, regex in ipairs (regexes) do
		local match = line:match (regex)
		if match then
			--print (match)
			
			local x_id = line:match "id=(%d+)"
			
			if not dry_run then
				os.execute ("xinput disable " .. x_id)
			end
			--print ("Disabled xinput " .. x_id)
			disabled_any = true
			break
		end
	end
end

if disabled_any then
	print "Disconnected numpads from Xorg"
	os.exit (0)
else
	print "No numpads disconnected"
	os.exit (1)
end
