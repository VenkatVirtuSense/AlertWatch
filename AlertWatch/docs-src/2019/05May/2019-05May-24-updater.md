# 2019 05May 24th
# Alert updater

## Overall plan

Make the simplest possible updater that could work and hook it into
AlertWatch and the fake notifications server.

What's the simplest thing that could work?

The notifications server somehow tells us what version to be on.
If we're not on that version, and if Alert is stopped:

1. Contact the update server and download that version
2. Unpack it
3. Run the self-update script which will block until we exit
4. Exit AlertWatch
5. The self-update script will flip us to the expected version
6. The new version of AlertWatch starts.

## Individual steps

1. [DONE] What version are we on? For now, just stat the symlink - 
We can always be more clever later.

2. [DONE] The notifications server has to tell us the expected version

## Plan for next week

This matches the JPEG diagram in the same docs folder as this text file:

1. AlertWatch sends the heartbeat to the notifications server as before. 
However, the notifications server reply includes an update command.

2. Since VirtuAlert is not running, AlertWatch kicks off the updater, 
sending it the version to update to. The updater runs in a separate 
process to let AlertWatch's code be simpler. We don't want an updater 
crash to crash AlertWatch (and VirtuAlert) and require a power cycle.

3. The updater sees that the requested version is not downloaded, and 
downloads it from the update server.

4. The download takes some time.

5. While the updater is running, AlertWatch's normal heartbeat tick also 
checks whether the updater is done. If the updater's still working, 
nothing happens.

6. When the download finishes, the updater verifies its cryptographic 
signature and checksum, similar to the VstBalance updater. This takes 
some time.

7. When the verification finishes, the updater unpacks all the files 
into a temp directory. I decided not to do delta updates yet, because 
the full downloads are small and delta updates would create a lot of new 
testing surface. So every download and unpack will download and install 
the whole ~6 MB VirtuAlert + AlertWatch + AlertUpdater package.

8. When the unpack finishes, the updater uses an atomic rename to put 
the new version into the versions folder. The updater then exits.

9. AlertWatch sees that the updater has exited and checks whether the 
new version folder exists. It does. All that remains now is to flip the 
symlink. This operation is supposed to be too simple to fail, and it is 
the critical step where we can end up with the system needing remote 
service if something goes wrong.

AlertWatch launches the "flip after AlertWatch exits" script (in the 
Updater column) and exits. This script is separate from the main updater 
process, because the updater is a long-running child process of 
AlertWatch, treated the same as VirtuAlert - If the updater hangs or 
crashes, AlertWatch has to be responsible for it cleaning up and exiting 
or restarting properly. The flip script however, must be run detached so 
that it can outlive and reboot AlertWatch.

10, 11, 12. The "flip after AlertWatch exits" script waits until 
AlertWatch exits. When it's confirmed that AlertWatch is not running,
it flips the symlink, reboots AlertWatch, and exits.

13. The new version of AlertWatch continues running.

I broke these steps into 3 sort of "sprints" for next week.
Let's call them A, B, and C.

Sprint A is "Write the updater exe or script."
This means completing steps 3, 4, 6, 7, and 8. The updater
can be tested independently of the other sprints.

Sprint B is "Call the updater from AlertWatch."
This covers steps 2, 5, and 9. Sprint B depends on Sprint A.

Sprint C is "Let AlertWatch reboot into a new version of itself."
This covers steps 10, 11, 12, and 13. This can be tested independently 
of the other sprints.

So I can either do them ABC or CAB or ACB, as long as A comes before B.
