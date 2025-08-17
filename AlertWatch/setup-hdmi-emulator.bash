#!/usr/bin/env bash

if [ "$#" -lt 1 ] 2>/dev/null
then
    exit 1 # exit the script as no args passed in
fi

# The .xprofile file is executed at the start of your X session, making it a good place to put commands that require access to the X server.
SCRIPT_PATH="/home/vst/.xprofile"

if [ "$1" == false ]; then
    xrandr --output HDMI-1 --off > /dev/null 2>&1
    xrandr --delmode HDMI-1 1920x1080_60.00 > /dev/null 2>&1
    xrandr --rmmode 1920x1080_60.00 > /dev/null 2>&1
    sudo rm -f "$SCRIPT_PATH"
    exit 0
fi

if [ "$1" != true ]; then
    exit 0
fi

SCRIPT_CONTENT='#!/bin/bash
xrandr --newmode "1920x1080_60.00" 173.00 1920 2048 2248 2576 1080 1083 1088 1120 -hsync +vsync
xrandr --addmode HDMI-1 1920x1080_60.00
xrandr --output HDMI-1 --mode 1920x1080_60.00 --same-as DP-1' # make the virtual HDMI-1 display a mirror of the DP-1

echo "$SCRIPT_CONTENT" | sudo tee "$SCRIPT_PATH" > /dev/null 2>&1
sudo chmod +x "$SCRIPT_PATH"

bash "$SCRIPT_PATH" > /dev/null 2>&1