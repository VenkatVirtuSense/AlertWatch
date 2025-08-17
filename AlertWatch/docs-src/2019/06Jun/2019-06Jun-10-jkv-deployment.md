# 2019 06Jun 10th
# Regarding upcoming JKV deployment on the 17th

Checklist for all Orbbecs:

Easy steps:
- Get equipment tags from Anna
- Get serial number to use with cloud from Jyothsna or Mengyuan
- Note down TeamViewer ID / password / machine ID / flash ID
- Pick the final version of VirtuAlert / AlertWatch

Longer steps:
- Create signed VST and JKV configs on dev laptop (Both should use final serial number)
- For testing, use VST config
- Make sure all 10 sensors are on the final version
- Put JKV config on SD card
- Power on and manually copy config to internal memory
- Reboot and verify config

Anna might not be able to assign equipment tags until Wednesday so I'm using
the cloud serial numbers (10000002 to 10000011) as temporary tags.

10000001
Machine ID    a07d7 3a922

10000002
Machine ID    04148 e7caa

10000003
Machine ID    6a708 f3bc2

10000004
Machine ID    2b2f5 f3129

10000005
Machine ID    27be7 c9d4a

10000006
Machine ID    51ef8 9c088

10000007
Machine ID    298f8 6789b

10000008
Machine ID    a8783 0d932

10000009
Machine ID    f84c4 7b286

10000010
Machine ID    e3e01 7b334

10000011
Machine ID    2a299 c1b55

api-key.txt got corrupted?
"<?xml version="1.0" encoding="utf-8"?"

I ran AlertWatch with the 'time' command for almost 4 minutes.
It showed 0.48 seconds of user CPU time and 0.29 of system. I'm not sure
if that is per CPU core or overall. It's either 0.32% or 1.3% of the CPU.
So not a whole lot. We could probably slow down the heart beat if we 
want an easy way to reduce that CPU time.
