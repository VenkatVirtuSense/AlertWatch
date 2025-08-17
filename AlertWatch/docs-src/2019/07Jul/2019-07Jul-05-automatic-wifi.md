# 2019 07Jul 05th
# Checklist for testing automatic WiFi connection

So far it's working except that I need root permissions to write to the SD card.
There should be a way to fix this.

To fix the SD card needing root permissions to write files:
https://linuxnewbieguide.org/how-to-mount-a-usb-stick-as-a-non-root-user-with-write-permission/

which recommends adding "umask=000" to the mount options. I also added utf8 just in case.

However, this requires changing /etc/fstab, which is in the system image.
We can make this change manually over TeamViewer for the 11 production sensors,
but the updater can't do it automatically.

I wrote up a diagram for the WiFi decision tree.

## Testing checklist items

To test all branches of the decision tree and related code, I'll need to test combinations of these:

1.  config.enable_auto_wifi == false (Configuration 3)
2.  config.enable_auto_wifi == true (Configurations 1 and 2)
3.  We should try to reconnect WiFi if the heartbeat is blocked / timing out / HTTP 404 / HTTP 500 (Step 11, Step 12)
4.  If we aren't trying to reconnect WiFi, and the heartbeat is working, we don't start
  trying to connect (Step 9)
5.  If we aren't trying to connect to WiFi, the WiFi script will be stopped (Step 10)
6.  If the WiFi script takes too long, it will time out and be stopped (Step 7)
7.  The SD card is not plugged in (Clearing procedure)
8.  The SD card is plugged in but wifi.json doesn't exist (Step 1)
9.  wifi.json exists but isn't valid JSON (Step 2)
10. wifi.json is valid JSON but doesn't have the networks array in it (Step 3, Step 4)
11. The networks key is an empty array or is not an array (Step 5, Step 6)
12. The correct SSID and password aren't in the JSON (Step 7)
13. If wifi.json changes for any reason, it should load the new version (Step 7, Step 9)
14. If wifi.json doesn't change, it should cycle through the networks array until we get a connection (Step 7)
15. If the system date is before 2019, we should try to connect to WiFi and not send any HTTPS requests and not launch VirtuAlert. This one isn't tested - There isn't a trivial way to check what we're sending without changing the configuration, and if we send something and it fails, it doesn't matter much. VirtuAlert could only be running if we're in the "always_on" configuration, which is not used anymore.
16. The 'ubuntu' user on the Orbbec has write permissions to the SD card's config partition. (Step 9)

## Testing procedure

### Put the Orbbec into a clear state

Do this before each test procedure to make sure the Orbbec doesn't remember any WiFi credentials.

1. Stop AlertWatch.

2. Open the WiFi icon in the upper-right and click "Edit Connections". Delete anything under WiFi.

3. Open watchdog-config-local.json and make sure "enable_auto_wifi" and "show_wifi_debug" are set to the correct values for the configuration you're testing.

4. Run "sync" from the command line, then unplug the Orbbec's power.

5. Pop out the microSD card and put it in an SD adapter. On another computer, rename "wifi.json" to "not-wifi.backup". Safely remove the SD card, but keep it in the adapter. Don't edit "not-wifi.backup" during the test. Only edit "wifi.json". If "not-wifi.backup" was already created in a previous step, just delete "wifi.json".

6. Make sure there is no Ethernet cable plugged into the Orbbec and no USB WiFi adapters.

7. Plug the Orbbec's power back in. It should not connect to WiFi. If it does, fix this checklist.

8. Make sure that AlertWatch is running. 

9. Make sure that the system date is in or before 2018. Typically it is 2016-02-11.

Expected outcome: The Orbbec now has no stored WiFi credentials on internal memory, and the SD card is
not in it. Items 2 and 7 are covered by this.

### The contents of 'wifi.json'

For the first part of the test, we won't use wifi.json directly. We'll move it to "not-wifi.backup" so that we can test cases where wifi.json itself is totally wrong. not-wifi.backup has the correct JSON in it.

The file "not-wifi.backup" should have 3 sets of network credentials in it, in this order:

1. One with the wrong SSID, e.g. "Obviously Not VirtuSense 4.2 KHz". This one will fail quickly.

2. One with the right SSID, but wrong password, e.g. "Potato Chips". This one will retry repeatedly until AlertWatch hits the 25-second timeout and stops the WiFi script.

3. One with the right SSID and password. When this one succeeds, AlertWatch will appear to keep trying the other networks, but the WiFi script will return early without changing anything. Once AlertWatch notices that the heartbeat replies are coming through, it will stop trying to connect.

### Testing each configuration

Before testing, make sure that an endpoint is set up so you can see if the heartbeats are going through.

Steps 1-6 should result in nothing happening. Step 5 should result in AlertWatch attempting to connect to WiFi, but failing.

For configuration 3 (See "Configurations" below), all steps should result in failure to connect to WiFi.

At no point should AlertWatch crash, hang, or exit.

1. Put the microSD card in the Orbbec. Since the filename is wrong, nothing should happen in AlertWatch. xfce should display a "Volume mounted" notification, and you should be able to see the folder in /media/ubuntu/VST_SD_config in the command line or in a GUI file manager. (Item 8)

2. Create the "wifi.json" file but make it invalid JSON: "{{{". AlertWatch should say that it reloaded the config, but that the config is not valid. (Item 9)
 
3. Make wifi.json valid but not an object: "[]"

4. Make wifi.json a blank JSON object: "{}". Same invalid config messages as Step 2. (Item 10)

5. Make the networks array empty: {"networks": []} (Item 11)

6. Make "networks" a number: {"networks": 5}

7. Copy all the incorrect credentials from not-wifi.backup into wifi.json. Let it run for a couple minutes to cycle through all the incorrect credentials and back to the first one. You should see the WiFi icon spinning in the upper-right corner of the desktop. The NetworkManager applet may pop up and ask for a password. Just ignore it. Don't close it, don't type in it. (Items 6, 12, 14, 16)

8. Make sure that the WiFi script is running in Task Manager. It's called "lua5.3 (something something) connect-to-wifi.lua" and can be found by sorting by task name.

9. Finally, copy not-wifi.backup to wifi.json. For Configuration 3, just connect the WiFi manually. After the invalid configuration times out, the Orbbec should successfully connect to WiFi, activate NTP, send a heartbeat to the endpoint, receive a reply, and stop trying to connect. Make sure the system date is up to 2019 or later. Optionally, send the "on" command from the endpoint and test VirtuAlert too. (Item 4, 13)

10. Make sure that "connect-to-wifi.lua" is NOT running in Task Manager. (Item 5)

11. Click on the WiFi icon and disconnect from WiFi. When the heartbeat reply fails to come through, AlertWatch should reconnect to WiFi by itself. This should go a little faster since the system date is already correct. Configuration 3 won't recover from this. (Item 3)

12. If you're using the fake endpoint, close it. AlertWatch should try to reconnect to WiFi by itself. This will only be visible if show_wifi_debug is true. Since nmcli is already reporting that the WiFi is connected, nothing will happen. (Item 3)

### Configurations

There are 3 configurations we want to test:

1. enable_auto_wifi = true, show_wifi_debug = true
    Do this one first since the debug messages are the easiest way to see if something goes wrong.
2. enable_auto_wifi = true, show_wifi_debug = false
    Do this second. The WiFi and heartbeat behavior should be the same, but the console won't have a bunch of debug messages in it.
3. enable_auto_wifi = false, show_wifi_debug = false (Item 1)
    Do this last. The Orbbec should not connect to WiFi, the heartbeat will never be received, and there won't be any debug messages since they are only generated if we're doing WiFi decision-making, and they are still disabled.

There is no point in testing with the WiFi feature off and the debugging on.

Be sure to clear the Orbbec's stored WiFi credentials between each configuration.
