# 2019 06Jun 06
# A checklist for testing new images

1. Flash the image onto a test Orbbec
2. Make sure there is no SD card on the test Orbbec
3. Connect KVM and power on the Orbbec
4. Make sure the 'ubuntu' user is automatically logged into xfce
4.a. Make sure TeamViewer pops up and asks you to sign the EULA
5. Make sure the disk is not full with 'df -h /'
6. Make sure AlertWatch is running with 'screen -dRU AlertWatch'
6.a. If not, check the installed-version symlink
7. Click on the network connection icon and make sure the WiFi
is on and scanning for networks
8. Make sure ntp is running with 'sudo systemctl status ntp'
9. Prepare an SD card and put it in the Orbbec
10. Make sure both the SD card partitions are mounted
10.a. Make sure the file manager window does NOT pop up when they're mounted
11. Make sure AlertWatch reconfigures itself. 'screen -dRU AlertWatch'
    should show that AlertWatch is waiting for its minimum date
12. Make sure the wifi is connected
13. Make sure NTP activates and corrects the clock
14. Make sure AlertWatch is sending the heartbeat to whatever endpoint
    was configured
15. Send the 'on' command from the endpoint and make sure VirtuAlert comes up
16. Check the Orbbec's IP address. From another computer...
16.a. Ping the Orbbec and make sure it responds to ping
16.b. Try to SSH into the Orbbec and make sure the connection is refused
17. Send an update command from the endpoint and make sure AlertWatch can
    self-update
