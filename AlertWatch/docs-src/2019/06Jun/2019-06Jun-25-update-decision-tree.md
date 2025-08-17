# 2019 06jun 25th
# Regarding the auto-updater decision tree

Hithesh and I agreed on changing the updater decision tree to make it easier
to deploy updates and easier for the cloud team to implement their part of
the update process.

## Prescriptive and descriptive documentation

On a tangent, this question recently came up:

When making changes to the code, should we update the documents first, or
update the code first?

I didn't have time to think up a thorough answer, but there's really two kinds
of documents: "Descriptive" and "Prescriptive".

Descriptive documents are when the code is written and you document the code.
The document *describes* how the code already looks. We'll be writing a lot
of these as we add new documents for existing code.

Prescriptive documents are written before the code and are part of the design
process. These are also valuable for planning and communicating within and
between teams.

As an example, the updater decision tree already has a descriptive document
in docs/2019/05May/2019-05May-31-update-decision-tree.dia, which you can view if you've
got Dia installed. There is also a rendered PDF version somewhere. That
diagram even says, "Based on AlertWatch Git commit 62dde710..." to tie it to
the immutable Git commit that I was looking at when I wrote the document.

However, now that we agreed to update the design, the documentation process
must flow the other way. I copied that document and made 
docs/2019/06Jun/2019-06Jun-25-update-decision-tree.dia. I cleared out the text
referencing the Git commit and replaced it with "This document is prescriptive",
because the code that it will describe has not been written yet. Once the code
is written, I can review that document and either change it, or make another copy,
to reference that future commit.

## Changes to the update decision tree



## Other changes to the code

Alert will be stopped as soon as an update command is received.

If the notifications server is sending us an expected version, we won't
poll the update server at all. This will save a little network traffic.

Updates take priority over the "always_on" config flag: Sending an update
command will always stop VirtuAlert.

## Known issues

### It may take an extra timer tick to restart the updater after it's been stopped.

Having the code for stop-and-restart combined looks complicated, so I may separate them.

## Testing checklist

These configurations should be tested: (Changes emphasized)

1.
updater_timeout to 3600000 (3,600,000), updater_relaunch_period to 60000 (60,000)
"sleep 300" command enabled in updater.bash

2.
**updater_timeout to 5000 (5,000)**, updater_relaunch_period to 60000 (60,000)
"sleep 300" command enabled

3.
**updater_timeout to 3600000 (3,600,000)**, updater_relaunch_period to 60000 (60,000)
"sleep 300" command **disabled**

4.
updater_timeout to 3600000 (3,600,000), **updater_relaunch_period to 5000 (5,000)**
"sleep 300" command disabled

5.
updater_timeout to 3600000 (3,600,000), **updater_relaunch_period to 5000 (5,000)
"sleep 300" command **enabled**

Do each configuration with the command set to "off" and then to "on".

Configuration 1 will test if updates are cancelled properly when the expected
version changes midway through an update.
Change versions as soon as you confirm the debug messages.

Configuration 2 will test if updates time out properly when the updater hangs.
Wait 5 seconds after changing versions to see if the updates time out.

Configuration 3 will test updates failing without hanging if the expected version is bad.
Change versions as soon as you confirm the debug messages.

Configuration 4 will test whether updates are relaunched after the relaunch period
Wait 5 seconds after changing versions to see if the update relaunches.

Configuration 5 will test whether updates are allowed to stay running after the relaunch period.
Wait 10 seconds after changing versions to see if the update keeps running,
since the relaunch period should not apply to timeouts.

Within each of the 10 configurations, set these expected versions in order:

1. "" (Blank)
2. "dev" or whatever the installed version is
3. "blurgh" or some bogus version that doesn't exist
4. "blurgh2", some different bogus version
5. ""
6. "blurgh"
7. "dev"
8. ""

This should cover all interesting possible transitions:
- Blank to and from dev
- dev to and from a new (although bad) version
- Between different bad versions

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
