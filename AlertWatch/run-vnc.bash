#!/usr/bin/env bash

sudo DISPLAY=:0 x11vnc \
-auth guess -forever -loop -repeat \
-rfbauth ~/.vnc/passwd \
-rfbport 5900 -shared -ncache_cr -ncache 10

