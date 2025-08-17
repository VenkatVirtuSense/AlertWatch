#!/usr/bin/env lua5.3

-- A more automated attempt at testing, since the signatures have lots and lots
-- of edge cases.

-- The old signatures are binary. To store them easier, just shell out to
-- the system's base64 executable.

-- Lua can't read and write to a process at the same time but 
-- all the interesting strings are already base64 in here somewhere.

-- I want to keep this script in the make-release process, but 
-- I also want to hide all the annoying debug stuff it prints.

local enable_printing = false
local function maybe_print (...)
	if enable_printing then
		return print (...)
	end
end

local function append_base64_to_file (fn, base64)
	local p = io.popen (('base64 -d > "%s"'):format (fn), "w")
	p:write (base64)
	p:close ()
end

-- The JSON can be stored directly as text in the Lua source
local function append_to_file (fn, text)
	local f = io.open (fn, "ab+")
	f:write (text)
	f:close (text)
end

local function rm_force (fn)
	exec (('rm -f "%s"'):format (fn), 0)
end

local function write_file (fn, bytes)
	local f = io.open (fn, "wb")
	f:write (bytes)
	f:close ()
end

local function cat_old_and_json_signatures (fn, old_base64, new_text)
	rm_force (fn)
	append_base64_to_file (fn, old_base64)
	append_to_file (fn, new_text)
end

-- Don't ever generate JSON by concatenating untrusted sources.
-- In this case we are the source.

local function json_sig_from_array (signatures)
	local signature_fragments = {}
	
	for _, sig_params in ipairs (signatures) do
		if sig_params then
			table.insert (signature_fragments, (
				'\t\t"%s": {"sig_hex": "%s"}'
			):format (
				sig_params.pub_key, 
				sig_params.sig_hex
			))
		end
	end
	
	local signatures_json = table.concat (signature_fragments, ",\n")
	
	return ([[
{
	"version": "2019-07Jul-19",
	"signatures": [
%s
	]
}
	]]):format (signatures_json)
end

local function json_keyring_from_array (keys)
	local key_fragments = {}
	
	for _, key in ipairs (keys) do
		table.insert (key_fragments, (
			'\t"%s"'
		):format (
			key
		))
	end
	
	local keys_json = table.concat (key_fragments, ",\n")
	
	return (('[\n%s\n]'):format (keys_json))
end

-- Old signatures, base64-encoded.
-- An old-format signature has to be 64 bytes long.
-- There's only one public key that's valid, which is why
-- we're moving away from them.

local valid_old_sigs = {
	alice = {
		"PJ9FbsOCGrQ7bHGmvofKP1v2JJaxobdB51NrOKEp3e3bq6ydxLYhSXIGqzzRPqY1Nsd4sSNyjkHHV7lhRTHqDg==",
	},
	bob = {
		"9UPVzWq36qaQT/4JkI2OcqN8doWxa7uQaOmBiIAGVyKAjTjoGhJbDsxuuF5uv+li/ewX7gBbigBqubgoGnA8Dg==",
	},
}

-- Public keys for the new format. The production one is Troy's (until it's expired)
-- and A and B are testing ones that will be deleted after the tests are finished.

local keys = {
	prod = "49f64e5df61617a54ca28a58f19dd8f14d266e8a1237e2f26c50cf7a74591fd4",
	a =    "12eb4e70814ca9dbfbf93dfafe41809cc05d130fedab8460231c26658ac32ca7",
	b =    "e22e703c4e76ffcdea9237fb6d8c61f14745eb5d17043703517b1dc2d4a020b6",
}

local valid_new_sigs = {
	alice = {
		prod = 
			"c87f08b9615d4b1e9431a65c3c4a326a73368c1396a9a8a365564f7d822f32f1" ..   
			"7f3a3be2415e99209cba4484f66226f7968b868901e8656c6b6344b5efa31c05",
		a = 
			"7955b5590bed8c6bd32dfd8f17917b4383d3e6acf7cc7c5ab1dd67f22c0c678d" ..
			"1bfa65cb801dcdfe0bb1f74ee1cfa6ee83ea7fc50e56bee4b47db0561bfc6006",
		b = 
			"37145caea8aa720f02c7427e4d0171cfe783faf44141205768384a1d1b8c9725" ..
			"bfba44c6150aef5a1ec54b6035be270dbc73a5b34e88e132cef304a6f2024405",
	},
	bob = {
		prod = 
			"b68652b31b66aadef9ecb50c73ac6dc20890ba2d9705fc06f8de25bfd807c575" .. 
			"f9c9bdfd2dd14bec4e6e5d370aa42b1b2e1a0086765879addf4235ac10471a0b",
		a = 
			"d72202c8b32960ae86eb2668628aab7d6407639fafc484c0ab54cda782926c11" .. 
			"fdcb228a3c1aa9a5df2089fe0dedcde1878c4478849f8413c006cb9446d1af04",
		b = 
			"0448e7e6509fe6c54807ae7e83e6d5d9d0ba7ffb263d82a408c06908a99ea465" ..
			"7d7912c1eafb92ba1096fe378a8f81d7f6bbfa887282a97e4241751f12d58108",
	},
}

local function get_valid_sig (key_name, file_name)
	if key_name == nil or file_name == nil then
		return nil
	end
	
	return {
		pub_key = keys [key_name],
		sig_hex = valid_new_sigs [file_name][key_name],
	}
end

local function cartesian_join (func, table_a, table_b)
	local t = {}
	
	for _, a in ipairs (table_a) do
		for _, b in ipairs (table_b) do
			table.insert (t, func (a, b))
		end
	end
	
	return t
end

local self_test = false

if self_test then
	maybe_print (json_sig_from_array {
		{
			pub_key = keys.prod,
			sig_hex = valid_new_sigs.alice.prod,
		},
		{
			pub_key = keys.a,
			sig_hex = valid_new_sigs.alice.a,
		},
	})

	maybe_print (json_keyring_from_array {
		keys.prod,
		keys.a,
		keys.b,
	})

	local cart_test = cartesian_join (function (a, b)
		return a .. ":" .. b
	end, {
		"begin",
		"start",
		"open",
	}, {
		"end",
		"stop",
		"close",
	})

	for _, combo in ipairs (cart_test) do
		maybe_print (combo)
	end
end

local valid_new_sig_pairs_alice = cartesian_join (function (key_name_1, key_name_2)
	local a_params = get_valid_sig (key_name_1, "alice")
	local b_params = get_valid_sig (key_name_2, "alice")
	
	return json_sig_from_array {a_params, b_params}
end, {
	"prod",
	"a",
	"b",
}, {
	"prod",
	"a",
	"b",
})

for _, combo in ipairs (valid_new_sig_pairs_alice) do
	maybe_print (combo)
end
