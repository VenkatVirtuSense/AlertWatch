# Plan for automated testing

(Not everything in here is implemented, but most of it is, as of 2019 Aug 28)

A test case consists of inputs and expected outputs. One of the goals is to make VirtuAlert reasonably deterministic, so that if we give it the same inputs, we would always get the same outputs. The same as a pure mathematical function.

To run the tests, I'm creating a program AlertTester in the AlertWatch repo. This way they can share the same 3rd-party dependencies like the JSON and XML libraries. However I'm not planning to have them share first-party code much because it could risk breaking AlertWatch.

AlertTester works similar to AlertWatch: It's responsible for setting up the files VirtuAlert needs, launching VirtuAlert, then reading the actual output files after VirtuAlert exits, and comparing them to the expected outputs. Because of small changes in timing, we can't compare the files byte-for-byte, so AlertTester has some thresholds when evaluating the outputs. Like AlertWatch, AlertTester may eventually report to a command-and-control server on our LAN so that we can run tests across many Orbbecs in parallel without logging in to them all.

AlertTester is not able to test AlertWatch yet.

## Input and output files

Right now AlertTester controls 5 input files and 2 output files:

Inputs:

1. The VirtuAlert package. Since different versions will have different test results, the VirtuAlert binaries themselves must be considered as part of the input. Right now AlertTester always wipes its working directory and unpacks VirtuAlert from scratch, as if performing an update. In the future we could optimize some of these out, but it only takes about 1 second and the working directory is on the SD card, so I don't think it's a problem.

2. The .oni depth video.

3. The .csv numpad input file. I made a patch for OrbbecRecorder that allows us to record the .oni and .csv at the same time, with the .csv already synchronized to the depth video. Previously they had to be recorded separately and synchronized afterwards.

4. The dynamic settings file. Since the risk level will affect the test results, it must be controlled.

5. The local settings file.

Outputs:

1. A depth timing file that links the .oni depth time to the C++ steady clock. (Which in turn comes from a monotonic timer counting the uptime of the Linux kernel)

2. The curl log, with timestamps from the C++ steady clock. I've added a command-line option to VirtuAlert that allows AlertTester to force all the curl logs into a single file, and also truncate it instead of appending to it.

## Creating a test case

1. Use OrbbecRecorder to record the .oni depth video and .csv numpad input files. For a 10-minute video this will take 10 minutes.

2. Run AlertTester with the `--new-test-case` option, and specify all 5 input files on the command line. You must also specify the filename of the test case file, which will be written in a JSON format.

3. AlertTester will run VirtuAlert with the specified inputs and capture the expected outputs. For a 10-minute video this will take another 10 minutes, but it does not require any human attention.

4. When the test run is done, AlertTester will write the test case file, which has the filenames and hashes of the input and expected output files. Because the expected files are only written once, it's best to be safe and not use the Orbbec while it's creating a new test case.

Because we have to record all the data and also play it back, creating a 10-minute test case will take at minimum 20 minutes.

## Running a test case

1. Run AlertTester with the `--run-test-case` option, and specify the test case JSON file.

2. AlertTester will create a working directory on the SD card, install a fresh version of VirtuAlert there, and run the test. No human interaction is needed. For a 10-minute video this will take 10 minutes.

3. When VirtuAlert is done, AlertTester will read through the actual outputs, synchronize them, then compare them with the sychronized expected outputs referenced from the test case JSON. It will print some information to the console and exit. The outputs and temporary install of VirtuAlert are left on the SD card for debugging. Running another test case will wipe the working directory.

## Modifying a test case

This is something I threw in because it was easy and might be handy.

1. Run AlertTester with *both* the `--run-test-case` and `--new-test-case` options. AlertTester will load the JSON file specified by `--run-test-case` and save a new JSON to the file specified by `--new-test-case`. In this mode, the 5 input files are all optional and not required. This makes it easier to 'fork' an existing test if you only want to change one input, such as the local settings file or numpad input, without copy-pasting the filenames.

2. AlertTester will run the same as "Creating a new test case" above and write the new JSON file. Because it creates new expected outputs, this is not the same as a regression test. See "Known Issues" below.

The input and output test case files can have different names, at least in the current design. This is because `--run-test-case` loads the whole file into RAM before the test, and `--new-test-case` writes the whole file to disk after the test, so they don't clash. This could be used if you believe the expected output files are wrong and want to rewrite them without changing the test case name or any of the inputs.

## Multiple test cases

In theory the .oni format supports slicing into a video file, so we could have large videos and 
run tests over different sections of them. But for now I think it's better to have small tests so that we can find issues in the testing process quickly.

We could use a Bash script pretty easily to run multiple test cases, but eventually having a 'playlist' of tests will be integrated into AlertTester itself.

## File naming

Because we are storing between 1 and 8 files for every test case, I am worried about keeping them organized. The test cases look something like this: https://virtusense-dev.com/git/troye/AlertWatch/src/commit/d6d2ad51ffe2ce7af6fd1adf598bbc890b246870/AlertWatch/docs-src/2019/08Aug/2019-08Aug-20-automated-testing.json

The inputs are allowed to have human-editable filenames, but the outputs do not because they are entirely managed by AlertTester. Every file has a SHA256 hash so that we can tell files apart and find lost files even if the names are different on different computers.

Eventually I may have AlertTester check the files into a Git-like repository when it creates a test case, so then it can look them up by hash directly without any chance of the filename changing. This is how the VsBalance auto-updater works, but the updater has the advantage that humans are never allowed to interact with its data files. AlertTester is very difficult because we need multiple humans to have read/write access on disconnected computers, and the machines still have to be able to find everything.

I'd like to keep all the test data in a Git repo but I'm not sure how that will work. We will need the ability to create and send test data to each other somehow, and Git could do this. The only drawback is that it would be hard to run on the Orbbec directly if we have more than 32 GB of data in the Git repo - It just wouldn't fit.

## Known issues

As I'm writing this, I realized there isn't a short way to take a working test case and move it to a new version of VirtuAlert to perform a regression test. You'd have to modify the JSON files directly. So probably a different CLI option will be added that modifies a test case without modifying the expected outputs. I could also change the `--run-test-case` behavior so that, for example, you could pass `--alert-package` to modify just the VirtuAlert package for that test run without creating a new test case.
