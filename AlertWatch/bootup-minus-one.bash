#!/usr/bin/env bash

# Called by AlertWatch.desktop
# Runs some once-per-boot stuff like x11vnc and SecureLink, then 
# call bootup.bash

# This does NOT run when self-updating AlertWatch. Only bootup.bash does.

# Commented out - Far as I know we never deployed SecureLink
# /home/ubuntu/slink/bin/slstarter &

# This probably shouldn't be in prod - I really wanted it, but nobody else
# did. -- Trish
# x11vnc -listen localhost -shared -loop -forever -rfbport 5900 &

exec "$HOME/VirtuSense/VirtuAlert/installed-version/AlertWatch/bootup.bash"
