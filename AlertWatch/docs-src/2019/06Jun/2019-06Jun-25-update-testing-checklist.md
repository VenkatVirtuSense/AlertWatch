Configuration 1:
updater_timeout to 3600000 (3,600,000), updater_relaunch_period to 60000 (60,000)
"sleep 300" command enabled in updater.bash

Change versions as soon as you confirm the debug messages.

2.
**updater_timeout to 5000 (5,000)**, updater_relaunch_period to 60000 (60,000)
"sleep 300" command enabled

Wait 10 seconds after changing versions to see if the updates time out.

3.
**updater_timeout to 3600000 (3,600,000)**, updater_relaunch_period to 60000 (60,000)
"sleep 300" command **disabled**

Change versions as soon as you confirm the debug messages.

4.
updater_timeout to 3600000 (3,600,000), **updater_relaunch_period to 5000 (5,000)**
"sleep 300" command disabled

Wait 10 seconds after changing versions to see if the update relaunches.

5.
updater_timeout to 3600000 (3,600,000), **updater_relaunch_period to 5000 (5,000)
"sleep 300" command **enabled**

Wait 10 seconds after changing versions to see if the update keeps running,
since the relaunch period should not apply to timeouts.

Do each configuration with the command set to "off" and then to "on".

Within each of the 10 configurations, set these expected versions in order:

1. "" (Blank)
2. "dev" or whatever the installed version is
3. "blurgh" or some bogus version that doesn't exist
4. "blurgh2", some different bogus version
5. ""
6. "blurgh"
7. "dev"
8. ""

<div style="page-break-after: always;"></div>

Expected outcomes are:

1. No update, Alert running if command is "on"
2. No update, Alert running if command is "on"
3. Alert stops, update starts. 
	- Configurations 1, 2, and 5 will hang the updater, so the update will never finish. 
	- Configuration 3 will fail once. 
	- Configuration 4 will fail and retry every 5 seconds.
4. Alert stays stopped, update cancels and restarts.
	- 1, 2, and 5 should cancel the hanged update and start updating to blurgh2. They'll hang again.
	- 3 will cancel its relaunch period and start updating to blurgh2. It will fail and wait again.
	- 4 will cancel its relaunch period and start updating to blurgh2. It will try again every 5 seconds.
5. Alert starts up if command is "on", updates cancel and won't start
6. Same as step 3.
7. Same as step 5.
8. No change. Alert stays up if up, updates won't start.

Use a grid like this to check off each item:

"Off"
Config

    1 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
    2 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
    3 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
    4 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
    5 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8

"On"
Config

    1 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
    2 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
    3 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
    4 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
    5 - [] 1 [] 2 [] 3 [] 4 [] 5 [] 6 [] 7 [] 8
