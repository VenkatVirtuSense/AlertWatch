# 2019 06Jun 06
# Checklist for building a new Orbbec

## An SD card

1. Put the SD card in the flashing laptop.
2. Run the QuickFormat script to format it for what VirtuAlert is expecting. (about 5 seconds)
3. Safely remove the SD card from Windows.

We can do the SD cards in batches ahead of time. They aren't specific to the Orbbecs, all SD cards
are the same until VirtuAlert starts writing to them.

## The Orbbec

1. Take an Orbbec out of its box
2. Put an equipment tag on it
3. Flash our system image on it (11 minutes)
4. Put the SD card in, connect a keyboard, monitor, and mouse, and power on the Orbbec
5. Accept the TeamViewer EULA and note down the TeamViewer ID
6. Configure watchdog-config-local.json and VsAlertSettings-local.xml.
7. Send it an update command to auto-update to the desired version.
8. Do some manual tests.

Including time to fix some bugs in the image, it took me 15 minutes to
get an Orbbec from starting to flash to receiving its heartbeat on the mock server.

Unplugging the Orbbec and plugging it back in, it takes about 2 or 3 minutes
for the heartbeat to come back up.
