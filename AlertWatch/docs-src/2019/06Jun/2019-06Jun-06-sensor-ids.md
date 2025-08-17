# 2019 06Jun 06
# Regarding all the identifying numbers a sensor can possibly have
(Moved to https://virtusense-dev.com/git2/dev-team/Documents/src/branch/master/virtualert/id-numbers.md on 2020 10Oct 29)

Here's all the possible IDs:

1. Flash ID (Removed 2019 06Jun 10)
2. VST equipment tag
3. D-Bus machine ID
4. Sensor serial number
5. Instance ID
6. API key (Not an ID)
7. GNU Build ID
8. TeamViewer ID

We want to know these things about them:

a. Where does the ID come from? Who creates the ID?
   Can it ever change? How?
b. What can read the ID? Where is it sent to?

1. Flash ID
It turns out this is not unique per sensor. It's either a model number
of the flash chip or it's rewritten when we flash the Orbbecs. Either
way it's near useless.

2. VST equipment tag
a. This is the sticker we put on the Orbbecs when we first unpack them.
   You can change it by putting another sticker on. It cannot be changed
   in software.
b. There's no programmatic way to read it, but it is the easiest ID for
   a human to read if they have physical access to the sensor.

3. D-Bus machine ID
a. D-Bus is a communication software that different programs in Ubuntu
   use to communicate within the computer. However, D-Bus also has some
   network communication features, so it creates the file "/etc/machine-id"
   and puts a random hexadecimal string in there, if the file does not 
   already exist. The Ubuntu image provided by Orbbec has a fixed ID
   that is not unique, because they didn't delete the file before
   making the image. However, in our custom images I have fixed this.
   The file is absent by default and will be created on first boot.
   If you have root access to the Orbbec, you can change it in software.
b. Any user can read the machine-id file in software. AlertWatch prints it
   to the AlertWatch.log file but doesn't send it over the network yet.

4. Sensor serial number
a. We create this when we build the Orbbec. It's stored in the VirtuAlert
   and AlertWatch config files, which are read-write. We can rewrite it in
   software. I'm planning to copy it from the SD card at first boot. AlertWatch
   has code to support that.
b. Any software can read it. It's sent with the heartbeat and alert events
   to the cloud. This is the only ID that the cloud is aware of.

5. Instance ID
a. This is another random hexadecimal string that put in AlertWatch just
   in case. It's generated whenever AlertWatch boots, so it represents a single
   instance. It will change every time AlertWatch updates or reconfigures, and
   every time the Orbbec is rebooted.
b. AlertWatch writes it to the log and then does nothing with it. It could be 
   useful if we ever have to debug a case where two AlertWatch instances are 
   running.

6. API key (Not an ID)
a. This is a long random string that the cloud has to somehow give us to 
   act as a password for any cloud access. It's not really an ID, because it's
   supposed to be kept secret and rotated regularly.
b. AlertWatch and VirtuAlert both read it from their config files and use it
   to authenticate themselves with the cloud.

7. GNU Build ID
a. This is a feature that GCC supports, which automatically hashes the code in
   an executable and then puts that hash in a special comment section, so that
   every executable has a unique ID. This is created when VirtuAlert and AlertWatch
   are compiled, and it will be unique for every build. It isn't related to the
   sensor - If two sensors are running Alert v12.0.0, they should have the same
   Alert and AlertWatch build IDs.
b. AlertWatch reads its own build ID and prints it to the log or maybe just to
   stderr. It isn't sent anywhere yet.

8. TeamViewer ID
