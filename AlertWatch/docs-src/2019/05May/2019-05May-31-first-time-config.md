# 2019 05May 31
# Regarding first-time config of an Alert sensor

The first-time configuration is the "missing link" between a brand-new 
Orbbec that's just been flashed with our Alert system image, and an 
Orbbec that's ready to be deployed at a client site, with its serial 
number, API key, notifications endpoint, and Wifi credentials ready to 
go.

There are at least 4 possible methods to get this config data onto the 
Orbbecs:

1. A flash drive
2. The SD card
3. A server on our LAN
4. DTMF

They all have downsides:

The flash drive requires us to make sure the flash drive automounts.
AlertWatch will have to poll for new filesystems and read the config 
from them. This is probably the easiest approach, but I don't like that 
it introduces a new piece of hardware that has to be re-written many 
times and managed.

The SD card is supposed to be formatted as ext4, so unfortunately 
Windows cannot read or write it. We can have the Orbbec re-format the 
card as ext4 once the configuration is set, but I don't like that.

The network server seems like it would require a lot of maintenance 
effort. How does the Orbbec know its IP? How does the install technician 
get the configuration onto it?

I just put DTMF in here for fun. Maybe we could use it to bootstrap a 
network method - Have a laptop play the DTMF tones corresponding to the 
server's IP address, then the Orbbec connects out to that. What a pain.

# Notes for Monday's status meeting:

1. What did I do Friday?

I finished up some bugs in the auto updater for AlertWatch and continued 
working on the system image for the Orbbecs.

I documented the decision tree that AlertWatch uses to manage the 
updater.

v11.1.1 of Alert can update itself by pulling signed packages from a 
download server I'm running on DigitalOcean.

For the system image, I worked on some scripts that will automatically 
pack up an Ubuntu image suitable for first-time flashing. I'm breaking 
the image into layers so that we can update the Alert layer easily, maybe even 
as an optional part of the build process, without altering the 
underlying Ubuntu system.

I looked into adding a small FAT32 partition to the Alert SD cards. 
Right now we're using ext4 on the SD cards, which is a really nice 
filesystem that Windows cannot read. By shrinking that slightly and 
adding a 500 MB FAT32 partition, we can use a Windows laptop and some C# 
app (yet unwritten) to put the first-time configuration onto each 
Orbbec.

Together these 3 projects will:
1. Take a fresh-from-box Orbbec and get our software onto it (system 
image)
2. Configure that Orbbec automatically when its SD card is inserted 
(Unwritten C# app plus some tool to format the cards)
3. Keep our software up-to-date once configured (auto-updater)

2. What am I doing Monday?

Probably working on the SD card thing. Once I've made progress on that, 
I'll have to go back and make changes to AlertWatch to support the SD 
card configuration. The big goal for next week is to bring all that into 
a "1.0" system image where almost all of the manual steps are removed.

If we want, I could also put a channel system on the Alert download 
server, similar to Balance, so that we can push updates from our side. 
This would be temporary until the offshore team starts to provide the 
update signals.

3. Roadblocks?

Can't think of any right now.

Notes:

- Automatic testing for new versions in-lab
- Automatic testing for new versions on deployed Orbbecs



