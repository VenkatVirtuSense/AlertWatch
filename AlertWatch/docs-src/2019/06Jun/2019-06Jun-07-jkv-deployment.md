# 2019 06Jun 07
# Regarding the upcoming deployment of 10 Alert sensors to JKV

I need:
- The serial number of the testing sensor to test
- The Wifi SSID and password at JKV

We're in feature freeze for everything. I'm going to flash 
virtusense-orbbec-2019-06Jun-06 16-04-51.img on all 10 Orbbecs.
This has a SHA256 sum of 7ae838399723ed6ec3290cbb471a0260baf2ea5bbb74f19d79c6ca5f25492e1f

Any issues in the image will be fixed manually. Right now there don't
appear to be any show-stopper issues.

I'll build 2 or 3 sensors to test with and we'll have to document the
issues in the image so that they can be fixed on the others. We shouldn't
build all 10 until the first 2 or 3 are working.

The auto-updater and AlertWatch are fairly stable in v13.0.1, which is the
version baked into that image. 

The JKV wifi credentials are in here, gzipped:
H4sIANJ7+lwAA3WPwU7DMAyG736XSGXt2qooEhOCA1eOUw9u4nahbRLFSafy9GRMQnDgZMWO/+/z
WTlrSUXjbA9Gy495Uy54SCk/xqZssa2PotZFIaoCUbT1UIsW1YDNsW70OEDcPcmrGQ14CqthzlEs
E1Po0pBsTN0jMGWMxmCIJcD59ruHFZVArQMxy9Nz15bda9mVh+5Ud9XL76kYFlTzYjjKP+2AVrvV
fOLNXhawOk3S2DEgx5BUTIEymawYspTO5Fv5ufCuIbJaCibuPWCKF4HLJJ0nC1NwyUuYaRfrtEZ5
9Sg8z+DRhKthkuCDiy4XnuXbvL1X69PhUDy0Odj4repBW87pGNQla1O8OC0zwt3ndeblM8SU9b69
OeKwkPDBbKj2f5e/AG6ILCmwAQAA

The image with v13.0.0 was not able to configure itself from the SD card for 
some reason, so I manually copied the files over.

Orbbec build checklist: (About 15 minutes to flash, about 10 minutes for manual config / testing)
- Flash 2019-06Jun-06 16-04-51 image
- While it's flashing, prepare an SD card with the QuickFormat program. Make sure to use
  the version 2 SD card image since it fixes a bug in the ext4 partition.
- Power on
- Agree to TeamViewer EULA
- Note down TeamViewer ID
- `chown ubuntu:ubuntu /media/ubuntu/VST_SD*` (Skip this if you used the version 2 SD card)
- Copy config files from SD card
  e.g. `pushd /media/ubuntu/VST_SD_config` then cp to ~/VirtuSense/VirtuAlert then popd
- Kill AlertWatch and restart it so it'll pick up the config and get us on Wifi.
  Shortly after that, NTP should kick in and the heartbeat will show up.
- Use the mock endpoint to update to v15.0.0
- Make sure AlertWatch gets the on/off and starts / stops Alert
- Make sure Alert can send numpad events
- Reboot a few times as needed to shake out any bugs

I tried to flash two Orbbecs at once and AndroidTool definitely wouldn't let me. 
Sad face. If it were open-source there would be a way to add that, I bet.

I'm not gonna write down the whole machine-id but here's roughly where the sensors are,
as of 2019 06June 07 11:27 am:

Machine ID    04148e7caa
Serial number 00000016 (testing)
TeamViewer ID 1514475145

Machine ID    6a708f3bc2
Serial number 00000023 (testing)
TeamViewer ID 1298295931

Machine ID    2b2f5f3129
Serial number 00000024 (testing)
TeamViewer ID 1298301132
