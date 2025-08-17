# 2019 05May 23rd
# AlertUpdater design ideas

## Whose server is it anyway?

1. The updater only communicates with a server that we (Troy, Mengyuan, 
etc.) run.

2. The updater only communicates with a server that the cloud team 
(Junaid, Burhan, etc.) run.

The problem with #2 is that we have to communicate the design to them 
and get upload access to it and a bunch of stuff has to work perfectly.

The problem with #1 is that the updates are then not integrated into the 
web admin stuff, and I don't feel like maintaining an entire web backend 
by myself.

So here's a compromise:

3. The updater asks the cloud team's server what version to install, and 
then downloads that version from Troy's server.

This has the following nice features:

- Troy doesn't have to write any web backend code
- We can basically copy-paste the VstBalance update server design as 
  far as layout, software, cloud server, etc. goes
- The update server could be spread across a CDN some day if we want
- All the command-and-control type stuff is centralized in the cloud 
  endpoint.

There is at least one downside:

- The VstBalance update server has no concept of API keys, so if we 
copy-paste that, then the update server has the weak authentication that 
the VstBalance updater has.

Defense in depth says that even though anyone with access to an Alert 
sensor could steal the binaries, we should still try to secure the 
update server.

Stealing the binaries is not as bad as interfering with sensors that are 
deployed and monitoring patients. The update server is read-only, so 
the worst that can happen is a binary leak, which is not nearly as bad 
as the worst that can happen to the notifications server.

Conclusion:

In the interest of getting an MVP of the updater ready, I'll assume 
solution #3. We can change it later on to merge the servers or add auth 
to the update server if we want.

## How do updates actually happen?

In a much simpler way than VstBalance updates.

The watchdog will probably shell out to the updater, because I don't 
want the watchdog to crash if the updater crashes.

The watchdog will tell the updater which version to install. This will 
probably be some human-readable but short name like "v9.0.1" which is an 
actual version we already have.

The updater will download and install that version. Because of the 
version folder design, we can do an install without affecting any other 
files, including the active version. That is, any number of versions are 
installed "side-by-side" all at once. Like GoboLinux used to do, and 
Guix does.

As a safety thing, the watchdog will only run the updater if these 
conditions are met:

1. The notifications server is telling us to update to a version we 
haven't got installed.

2. The notifications server is giving us the "off" command to stop 
VirtuAlert.

If any of these conditions become false during the update, the watchdog 
kills the updater process and returns to normal behavior.

Once the updater finishes, someone still needs to flip the symlink to 
mark the new version as the live version. The watchdog needs to restart 
after the flip. It is probably safer if the watchdog is not running 
during the flip. This is the "self-update" part that can be tricky. In 
VstBalance's update I solved it by modifying our custom SFX to ping-pong 
with the updater - The updater would run the SFX and then stop itself, 
and when the SFX finished, the SFX would restart the updater.

I don't want the flip to happen if the updater never dies. For 
VstBalance, I check this by trying to lock the updater executable I 
think. Windows won't let you do anything to an exe while a program is 
running from it. Linux doesn't care, so that trick wouldn't work.

I could have the watchdog pass its PID as an arg to the flip script, so 
then it won't flip until that PID is no longer running. That's probably 
the best I can do for now. In theory it could have a false negative if 
the watchdog dies and the kernel spawns like 32,000 processes and reuses 
that PID before the flip script runs. Probably not an issue.

I ended up implementing that with the pkill command, which can 
pattern-match against the command used to launch the process. So that's 
more fool-proof. There's now a fork of the flip-symlink.bash script 
which waits until AlertWatch quits before flipping the symlink. I can 
just tack on something to re-run bootup.bash after that.
