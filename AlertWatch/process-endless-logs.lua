#!/usr/bin/env lua

-- Use: lua process-endless-logs.lua < logs-2019-11Nov-18.txt > logs-2019-11Nov-18.md
-- Give command-line arguments to whitelist Alert versions by hash:
-- lua process-endless-logs 62a88...

local function split_csv (line)
	local columns = {}
	
	for column in line:gmatch "[^,]*" do
		table.insert (columns, column)
	end
	
	return columns
end

local function array_to_set (a)
	local s = {}
	
	for _, x in ipairs (a) do
		s [x] = true
	end
	
	return s
end

local function hash_is_in_args (hash, arg)
	if not arg [1] then
		return true
	end
	
	local any_matches = false
	
	for _, whitelisted in ipairs (arg) do
		if hash:sub (1, #whitelisted) == whitelisted then
			any_matches = true
			break
		end
	end
	
	return any_matches
end

local function case_is_interesting (src_columns)
	local alert_version = src_columns [3]
	local case_hash = src_columns [5]
	
	if not hash_is_in_args (alert_version, arg) then
		return false
	end
	if not hash_is_in_args (case_hash, arg) then
		return false
	end
	
	if src_columns [9] == nil then
		return false
	end
	
	return true
end

local cases_by_branch = {}
local nicknames_by_branch = {}

local function process_line (line)
	local src_columns = split_csv (line)
	
	if not case_is_interesting (src_columns) then
		return
	end
	
	local alert_version = src_columns [3]
	local case_nick = src_columns [6]
	
	local branch = cases_by_branch [alert_version] or {}
	local cases = branch [case_nick] or {}
	
	local nicknames = nicknames_by_branch [alert_version] or {}
	nicknames [src_columns [4]] = true
	nicknames_by_branch [alert_version] = nicknames
	
	table.insert (cases, src_columns)
	
	branch [case_nick] = cases
	cases_by_branch [alert_version] = branch
	
	local interesting = {
		2,
		4,
		6,
		--7,
		9,
	}
	
	local dest_columns = {}
	
	for _, i in ipairs (interesting) do
		table.insert (dest_columns, src_columns [i])
	end
	
	--print (table.concat (dest_columns, ","))
end

for line in io.lines () do
	if line:match "^#" ~= nil then
		--
	else
		process_line (line)
	end
end

local alert_versions = {}
for alert_version, _ in pairs (cases_by_branch) do
	table.insert (alert_versions, alert_version)
end
table.sort (alert_versions)

for _, alert_version in ipairs (alert_versions) do
	local branch = cases_by_branch [alert_version]
	local nicknames = nicknames_by_branch [alert_version]
	local nickname = nil
	for n, _ in pairs (nicknames) do
		if nickname then
			nickname = "?"
		else
			nickname = n
		end
	end
	print (("Alert %s (%s)"):format (nickname, alert_version:sub (1,8)))
	
	local case_nicks = {}
	for case_nick, _ in pairs (branch) do
		table.insert (case_nicks, case_nick)
	end
	table.sort (case_nicks)
	
	for _, case_nick in ipairs (case_nicks) do
		local cases = branch [case_nick]
		local num_passed = 0
		local num_total = 0
		
		local sum_fore_tracking_us = 0
		
		for _, src_columns in ipairs (cases) do
			if src_columns [7] == "passed" then
				num_passed = num_passed + 1
			end
			
			local fore_tracking_us = tonumber (src_columns [9])
			
			sum_fore_tracking_us = sum_fore_tracking_us + fore_tracking_us
			
			num_total = num_total + 1
		end
		
		local percent_passed = num_passed * 100 / num_total
		local avg_fore_tracking_us = sum_fore_tracking_us / num_total
		
		if num_passed < num_total then
			print (("    %s - %.0f%% (%i of %i)"):format (case_nick, percent_passed, num_passed, num_total))
		else
			print (("     %s - %.0f%% (%i of %i)"):format (case_nick, percent_passed, num_passed, num_total))
		end
		
		for _, src_columns in ipairs (cases) do
			local interesting = {
				2,
				--7,
				9,
			}
			
			local dest_columns = {}
			
			for _, i in ipairs (interesting) do
				table.insert (dest_columns, src_columns [i])
			end
			
			--print (table.concat (dest_columns, ","))
		end
	end
end
