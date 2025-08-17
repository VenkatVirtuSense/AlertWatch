# Stuff to do to convert a production Orbbec into a test worker
This document is linked from [Trisha's index](https://virtusense-dev.com/git/Trisha/Journal/src/branch/master/helpful-links.md)

Install all these with apt:

- qt5-qmake
- qt5-default
- libstdc++-7-dev
- libcurl4-openssl-dev
- libsodium-dev
- libopenal-dev
- libaudio-dev

1. Clone AlertWatch repo into ~/VirtuSense/alert-watch-qt
2. Build AlertTester
3. Clone AlertTestCases repo into /media/ubuntu/VST_SD/tester-daemon
4. Clone VirtuAlertOrbbec into ~/eclipse-workspace/VirtuAlertOrbbec and fetch menyguan and troy's remotes
5. Fetch the VirtuAlert assets too with `git submodule update --init`
6. Get the dev alert_dependencies folder (not the same as production) from somewhere
7. Fix /run/virtualert
