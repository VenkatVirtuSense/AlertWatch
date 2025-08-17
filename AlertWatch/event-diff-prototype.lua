local function ev (type, time)
	return {
		type = type,
		time = time,
	}
end

local Types = {
	Monitoring = "Monitoring",
	Pause = "Pause",
	Resume = "Resume",
	Alert = "Alert",
	Warmup = "Warmup",
}

local SECONDS = 1000
local MINUTES = 60 * SECONDS

local mismatch_thresh = 500
local unrelated_thresh = 30 * SECONDS

local expected_events = {
	ev (Types.Monitoring, 1  * SECONDS),
	ev (Types.Alert,      30 * SECONDS),
	
	ev (Types.Warmup,     2  * MINUTES),
	ev (Types.Alert,      2  * MINUTES + 1 * SECONDS),
	
	ev (Types.Alert,      3  * MINUTES),
	ev (Types.Resume,     3  * MINUTES + 1 * SECONDS),
	
	ev (Types.Alert,      4  * MINUTES + 1 * SECONDS),
	ev (Types.Alert,      4  * MINUTES + 2 * SECONDS),
	
	ev (Types.Alert,      5  * MINUTES + 1 * SECONDS),
	ev (Types.Alert,      5  * MINUTES + 2 * SECONDS),
}

local actual_events = {
	ev (Types.Monitoring, 2  * SECONDS),
	ev (Types.Alert,      29 * SECONDS),
	
	ev (Types.Alert,      2  * MINUTES - 1 * SECONDS),
	ev (Types.Warmup,     2  * MINUTES),
	
	ev (Types.Resume,     3  * MINUTES + 0 * SECONDS),
	ev (Types.Resume,     3  * MINUTES + 1 * SECONDS),
	
	ev (Types.Alert,      4  * MINUTES + 0 * SECONDS),
	ev (Types.Alert,      4  * MINUTES + 1 * SECONDS),
	
	ev (Types.Alert,      5  * MINUTES + 2 * SECONDS),
	ev (Types.Alert,      5  * MINUTES + 3 * SECONDS),
}

local function diff_time (a, b)
	return math.abs (a.time - b.time)
end

local function diff (expected_list, actual_list)
	local claimed = {}
	
	for expected_i, expected in ipairs (expected_list) do
		local last_claimed = 0
		for i = #actual_list, 1, -1 do
			if claimed [i] and actual_list [i].type == expected.type then
				last_claimed = i
				break
			end
		end
		
		local best_i = nil
		local best_diff = nil
		local found_any = false
		
		for i = last_claimed + 1, #actual_list do
			local actual = actual_list [i]
			
			local time_diff_us = diff_time (expected, actual)
			
			if 
				not claimed [i] and
				expected.type == actual.type and
				time_diff_us <= unrelated_thresh
			then
				if not found_any or time_diff_us < best_diff then
					best_diff = time_diff_us
					best_i = i
					found_any = true
				end
			end
		end
		
		if not found_any then
			print (string.format ("Expected %i missing", expected_i))
		else
			claimed [best_i] = true
			if best_diff <= mismatch_thresh then
				print (string.format ("Expected %i matched to actual %i", expected_i, best_i))
			else
				print (string.format ("Expected %i matched to actual %i, time diff %i", expected_i, best_i, best_diff))
			end
		end
	end
	
	for i = 1, #actual_list do
		if not claimed [i] then
			print (string.format ("Unexpected actual event %i", i))
		end
	end
end

diff (expected_events, actual_events)
