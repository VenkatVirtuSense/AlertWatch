For general testing setup, see [2020-03Mar-25-automated-testing.md](https://virtusense-dev.com/git/Trisha/Journal/src/branch/master/src/2020-03Mar/2020-03Mar-25-automated-testing.md)

Creating a short test case:

    ./AlertTester \
	--virtu-alert-commit dev \ 
	--oni /media/ubuntu/VST_SD/AlertTestDataSetEssentials/07_05_2019-17_56_16_sittingAtEdgeOfBed.oni \
	--numpad blank.csv \
	--dynamic-settings ~/eclipse-workspace/VirtuAlertOrbbec/dynamicSettings.xml \
	--local-settings ~/VirtuSense/VirtuAlert/VsAlertSettings-local.xml

Resulting in '2019-09-04 11:00:06 run 7095e47f.json'

Create a test case but don't run VirtuAlert - Generate the expected curl and timing logs artifically
from the numpad event file:

    ./AlertTester \
	--make-events-from-numpad
	--virtu-alert-commit ... \ 
	--oni ... \
	--numpad something.csv \
	--dynamic-settings ... \
	--local-settings ...

Changed the local settings and re-run the test:

    ./AlertTester \
	--use-test-case /media/ubuntu/VST_SD/alert-tester/temp/2019-09-04\ 11\:00\:06\ run\ 7095e47f.json \
	--local-settings ~/VirtuSense/VirtuAlert/VsAlertSettings-local.xml

Resulting in '2019-09-04 11:03:45 run 1dec5dec.json'

Replay the test to see if it replicates.

    ./AlertTester \
	--use-test-case /media/ubuntu/VST_SD/alert-tester/temp/2019-09-04\ 11\:03\:45\ run\ 1dec5dec.json

Freeze the test case into the repository:

    ./AlertTester \
	--freeze-test-case /media/ubuntu/VST_SD/alert-tester/temp/2019-09-04\ 11\:03\:45\ run\ 1dec5dec.json

This will print a hexadecimal hash you can use to reference the test case later, and across different
computers. If you haven't changed the run.json file, it will match its name, e.g. 1dec5dec... for the 
above example.

You can use the hash prefix to launch a frozen test like this:

    ./AlertTester \
	--use-test-case-hash 1dec5dec

Creating a new test case with 

    ./AlertTester \
	--use-test-case-hash ae717af6 \
	--oni /media/ubuntu/VST_SD/AlertTestDataSetEssentials/07_09_2019-11_22_47.oni

Resulted in test case 430e6e79

This one had an issue where the last curl event happened after we'd run out of depth video
but before we'd closed VirtuAlert. I'm adding a place in AlertTester to handle it but it's
not a big deal right now I think.

Creating a new test case with

    ./AlertTester \
	--use-test-case-hash ae717af6 \
	--oni /media/ubuntu/VST_SD/AlertTestDataSetEssentials/06_25_2019-11_36_28_repeating_alerts.oni

