-- Usage: lua inflate-deltas.lua < delta-log.txt > log.txt
-- Decodes delta status logs from AlertWatch.

function split_csv (line)
	local cols = {}
	for col in line:gmatch ("([^,]+)") do
		local col = col:match "%s?(.*)"
		table.insert (cols, col)
	end
	return cols
end

local status = {}
local field_set = {}
local fields_sorted = {}

for line in io.lines () do
	local cols = split_csv (line)
	local any_new_keys = false;
	
	local i = 1
	local num_cols = #cols
	while true do
		if i > num_cols then
			break
		end
		
		local key = cols [i]
		
		-- There's a bug where the wifi_ip_address field has a comma in it.
		-- To get around this, just ignore the IPv6 address by skipping any keys
		-- that have a colon in them. None of our keys do.
		
		-- TODO: Remove this once the bugfix for the IP address field is deployed.
		
		if key:match ":" then
			goto skip_column
		end
		
		if not field_set [key] then
			-- Found a new key, regenerate our sorted list
			field_set [key] = true
			any_new_keys = true
		end
		
		i = i + 1
		
		do
			local value = cols [i]
			status [key] = value
		end
		
		::skip_column::
		i = i + 1
	end
	
	if any_new_keys then
		fields_sorted = {}
		for k, v in pairs (field_set) do
			table.insert (fields_sorted, k)
		end
		
		table.sort (fields_sorted)
		
		if false then
			print (string.format ("Got %i keys", #fields_sorted))
			for i, key in ipairs (fields_sorted) do
				print (i, key)
			end
		end
	end
	
	for i, key in ipairs (fields_sorted) do
		if i > 1 then
			io.write (", ")
		end
		
		io.write (key .. ", ")
		io.write (status [key])
	end
	
	io.write "\n"
end
