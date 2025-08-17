#!/usr/bin/env lua5.3

-- Execute the shell command 'cmd' and panic if its exit code
-- is not 'expected_rc'

local function exec (cmd, expected_rc)
	local _, _, rc = os.execute (cmd)
	if rc ~= expected_rc then
		error (cmd)
	end
end

exec ("cd ../build && make -j 4", 0)

local alert_watch_new = "../build/AlertWatch"
local alert_watch_old = "./AlertWatchCrypto-v18.x"

-- The first part of the test is done with the production public keys:
-- Both the fixed public key used in the old format, and the JSON keyring
-- used in the new format.

local fail_both = {
	"1.txt",
	"2.txt",
	"3.txt",
	"4.txt",
	"5.txt",
	"6.txt",
	"7.txt",
	"8.txt",
	"9.txt",
	"10.txt",
	"11.txt",
	"12.txt",
	"13.txt",
	"14.txt",
}

local pass_old = {
	"1-alice.txt",
	"1-bob.txt",
	"2-alice.txt",
	"2-bob.txt",
	"3-alice.txt",
	"3-bob.txt",
	"4-alice.txt",
	"4-bob.txt",
	"5-alice.txt",
	"5-bob.txt",
	"6-alice.txt",
	"6-bob.txt",
	"7-alice.txt",
	"7-bob.txt",
	"8-alice.txt",
	"8-bob.txt",
	"9-alice.txt",
	"9-bob.txt",
	
	-- I wasn't able to implement these yet, because I can't combine signatures
	-- from within Lua during the test's runtime.
	--[[
	"10-alice.txt",
	"10-bob.txt",
	"11-alice.txt",
	"11-bob.txt",
	--]]
}

local pass_new = {
	"1-alice.txt",
	"2-alice.txt",
	"3-alice.txt",
}

local pass_both = {
	"1-alice.txt",
	"1-bob.txt",
}

-- Use the old fixed public key from Git to verify a file with the old
-- crypto. If it's supposed to fail, pass '1' as expected_rc.

local function verify_old (fn, expected_rc)
	exec (('%s verify-file ../public.key "%s"'):format (alert_watch_old, fn), expected_rc)
end

for _, fn in ipairs (fail_both) do
	verify_old ("fail-both/" .. fn, 1)
end

for _, fn in ipairs (pass_new) do
	verify_old ("pass-new/" .. fn, 1)
end

print "Those should have all failed."

for _, fn in ipairs (pass_old) do
	verify_old ("pass-old/" .. fn, 0)
end

for _, fn in ipairs {
	"10-alice.txt",
	"10-bob.txt",
} do
	verify_old ("pass-old/" .. fn, 0)
end

for _, fn in ipairs (pass_both) do
	verify_old ("pass-both/" .. fn, 0)
end

print (("%i true positives, %i true negatives"):format (#pass_old + #pass_both, #fail_both + #pass_new))

-- Use the new JSON public key keyring from Git. This is the keyring
-- that ships with AlertWatch. This will have to be updated to use
-- the older keyring once Troy's 2019 July key is rotated off the keyring.

local function verify_new (fn, expected_rc)
	exec (('%s verify-file ../keyring.json "%s" 2> /dev/null'):format (alert_watch_new, fn), expected_rc)
end

for _, fn in ipairs (fail_both) do
	verify_new ("fail-both/" .. fn, 1)
end

for _, fn in ipairs (pass_old) do
	verify_new ("pass-old/" .. fn, 1)
end

print "Those should have all failed."

for _, fn in ipairs (pass_new) do
	verify_new ("pass-new/" .. fn, 0)
end

for _, fn in ipairs (pass_both) do
	verify_new ("pass-both/" .. fn, 0)
end

print (("%i true positives, %i true negatives"):format (#pass_new + #pass_both, #fail_both + #pass_old))

-- The second part of the test uses testing secret keys and a bogus
-- keyring with a purposely wrong extension (not .json). 
-- There isn't a trivial way to combine signatures in Lua and I don't have
-- a C++ function for it either, so I just made two secret keys when writing
-- this, and then I'll delete them when the test passes. If we have to update
-- it, just make more secret keys. Don't check them into Git.

-- Remove the file named 'fn' and don't worry if it doesn't exist

local function verify_new_testing_keyring (fn, expected_rc)
	exec (('%s verify-file fake-keyring.tmp "%s"'):format (alert_watch_new, fn), expected_rc)
end

-- These ones should always fail on the new update so it doesn't hurt
-- to test them with the bogus keyring as well
for _, fn in ipairs (fail_both) do
	verify_new_testing_keyring ("fail-both/" .. fn, 1)
end

for _, fn in ipairs (pass_old) do
	verify_new_testing_keyring ("pass-old/" .. fn, 1)
end

for _, fn in ipairs {
	"10-alice.txt",
	"11-alice.txt",
} do
	verify_new_testing_keyring ("pass-old/" .. fn, 1)
end

local function rm_force (fn)
	exec (('rm -f "%s"'):format (fn), 0)
end

-- Generate a secret key for the new format, then rename it as 'fn'

local function keygen (fn)
	local key_default = "release-signing-key.secret"
	
	rm_force (key_default)
	rm_force (fn)
	
	exec (("%s keygen"):format (alert_watch_new), 0)
	exec (('mv "%s" "%s"'):format (key_default, fn), 0)
end

-- Make two ephemeral keys and a bogus keyring for testing, then 
-- sign things with it and verify them.
-- Actually, that's not going to work well

--local key_a = "key-a.secret"
--local key_b = "key-b.secret"

--keygen (key_a)
--keygen (key_b)

local function read_file (fn)
	local f = io.open (fn, "rb")
	local bytes = f:read "*all"
	f:close ()
	return bytes
end

local function write_file (fn, bytes)
	local f = io.open (fn, "wb")
	f:write (bytes)
	f:close ()
end

local function read_public_key (fn, expected_rc)
	local p = io.popen (('%s print-public-key "%s"'):format (alert_watch_new, fn), "r")
	local hex = p:read (2 * 32)
	p:close ()
	return hex
end

local fake_keyring = "fake-keyring.tmp"

--local keyring_s = ('[\n\t"%s",\n\t"%s"\n]\n'):format (read_public_key (key_a), read_public_key (key_b))
--write_file (fake_keyring, keyring_s)

--print (keyring_s)

local function sign (secret_key_fn, fn)
	local p = io.popen (('%s sign-file "%s" "%s"'):format (alert_watch_new, secret_key_fn, fn), "r")
	local new_sig = p:read "*all"
	p:close ()
	return new_sig
end
--[[
for _, fn in ipairs {
	"pass-old/10-alice.txt.sig",
	"pass-old/11-alice.txt.sig",
	"pass-old/10-bob.txt.sig",
	"pass-old/11-bob.txt.sig",
} do
	rm_force (fn)
end
--]]

--write_file ("pass-old/10-alice.txt.sig", old_alice_sig .. sign (key_a, 

-- Clean up

--rm_force (fake_keyring)
--rm_force (key_a)
--rm_force (key_b)
                                                                 
print "Done."

