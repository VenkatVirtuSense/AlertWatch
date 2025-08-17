# AlertWatch

The watchdog that manages VirtuAlert and other subprocesses such as 
the WiFi script, the updater script, and the numpad handling script. It 
also forwards the heartbeat from VirtuAlert to the cloud.

## Folder layout:

- [config-endpoint](config-endpoint): An HTTP daemon that runs on the 
config server and receives the config heartbeat from AlertWatch.
- [docs-exported](docs-exported): Documentation in formats that are 
convenient to read but should not be edited, e.g. PDF, PNG, JPEG, HTML.
- [docs-src](docs-src): The editable source for the documentation, e.g. 
Markdown, Dia diagrams, etc.
- [include](include): C++ header files for AlertWatch
- [src](src): C++ source code files for AlertWatch

## Changelog

The changelog is in [changelog.md](changelog.md).

Making a production release requires the working directory to be clean, 
and then the changelog is updated within the working directory.

If for example, v1.0.0 is built from commit 0xdeadbeef, then if you open 
0xdeadbeef in Git, you won't see v1.0.0 in the changelog - It will only 
appear in future versions. This is because no file can contain its own hash, and
the Git commit hash covers the changelog file. The act of writing the commit hash
to the changelog and then committing the new changelog, changes the commit hash.

## Other files

Scripts and other files used to develop AlertWatch:

- AlertWatch.pro - The qmake project file for AlertWatch.
- make-dev-release.bash - Makes a release for dev / testing that has 
very few restrictions.
- make-release.bash - Make an official release intended for production, 
tags it in the VirtuAlert and AlertWatch repos, and updates 
changelog.md.
- run-just-alert.bash - Runs VirtuAlert by itself.
- run-watchdog.bash - Runs AlertWatch, but doesn't put it in a detached 
screen session.

Files that end up in the AlertWatch releases:

- 100-orbbec.rules - udev rules that put the numpad in /dev/numpad for 
us whenever it connects.
- AlertWatch.desktop - Shortcut file that xfce calls to autostart 
bootup.bash
- bootup.bash - A bash script that AlertWatch.desktop calls, which calls 
a couple other scripts and then runs AlertWatch in a detached screen 
session.
- config.key - A public key to verify signatures of configuration files.
- connect-to-wifi.lua - A Lua script that calls into the 'nmcli' 
NetworkManager client and tries to connect to the given WiFi network.
- disable-numpads.lua - A Lua script that calls into the 'xinput' 
program and disconnects our numpads from the X server.
- flip-after-exit.bash - Flips the version symlink, but only if 
AlertWatch isn't running.
- flip-and-relaunch.bash - Same as flip-after-exit.bash, but also 
launches the new version of AlertWatch. AlertWatch calls this script and 
then exits its own process as part of the automatic update procedure.
- flip-symlink-2.bash - A newer version of "flip-symlink.bash" which 
takes the whole file path so you can use tab completion. Try 
"./flip-symlink-2.bash versions/dev".
- orbbec-usb.rules - udev rules, related to the Orbbec depth sensor I 
think.
- public.key - A public key to verify signatures of update packages.
- updater.bash - A bash script that downloads, verifies, and unpacks a 
new version of Alert from the update server. AlertWatch calls this 
during the update procedure. It can be invoked manually from the command 
line, but it isn't fun to use.
- watchdog-config.json - The per-version config file that gets loaded 
first before loading per-sensor config.
- xfce4-power-manager.xml - This is supposed to disable the screensaver 
but I don't think it works.
