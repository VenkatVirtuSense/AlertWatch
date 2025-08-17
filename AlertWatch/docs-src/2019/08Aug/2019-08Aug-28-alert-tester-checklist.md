# Checklist for testing AlertTester

These are the 5 supported use cases:

1. Create a test case from input files
2. Create a test case from a base and different input files
3. Run a test case
4. Run a test case with different input files
5. Freeze a test run into a test case in the hash repo

In this document I'll use the following convention for ordering arguments, because
it matches the logic of how AlertTester works. The order will not affect how
AlertTester runs:

* use-test-case specifies a test case JSON file which is read first
* alert-package, oni, etc., any of the input file options come second because 
they override the input files specified by use-test-case.
* create-test-case comes last because writing the new test case JSON is always 
the last step.

## Test run naming

--create-test-case is always optional. AlertTester will always create a test run
JSON, but specifying --create-test-case allows you to pick the name if you want.

The default name is something like "<date> <time> run [<hash>] [comment].json". 
The date and time are in decreasing order of unit size (yyyy-mm-dd hh:mm:ss) 
and are put first so that all output files and the test run JSON will have the same prefix. 
The timestamp is captured at the beginning of the test run and must be the same 
for all output files. The hash is put after the word 'run' so that you can tab-complete 
the filename in a single shot if you have the timestamp and the word 'run' in bash's line buffer.
We could add a few words of comment after the hash, or in place of the hash, if we
want. Right now this is not supported in the program, but you could do it manually
after the file is written.

## Performance

I'm not sure how much it will affect VirtuAlert if we're doing other things on the
Orbbec. It's okay if you have to minimize something, but try not to compile or
browse the web or do anything that could slow down the tests and cause them to
fail, because they are sensitive to wall time.

Especially don't touch the Orbbec when creating a new test case, because if VirtuAlert
slows down there and speeds up later when running the test properly, it will never
pass.

## Glossary

- Actual outputs - Anything that VirtuAlert creates that we want to do regression
testing on. Right now, this is only the curl log. (And the timing log needed to
synchronize the curl log to the depth video)

- Evaluate - Comparing the actual and expected outputs of a test case to see if it
passed or failed. This is only possible if we have expected outputs from a test case
file specified in --use-test-case.

- Expected outputs - The outputs from a known-good version of VirtuAlert. These
are saved and referenced when we create a new test case. When we evaluate a test case,
the actual outputs and expected outputs are compared. If they are too different,
then the test case has failed.

- Inputs - Anything that VirtuAlert reads from that could possibly affect the outputs.
This includes the depth video, numpad inputs, settings files, and the VirtuAlert
binaries themselves.

- Test case - For us, a JSON file representing a single run of VirtuAlert.
It specifies the file names and hashes of all inputs and expected outputs, so
that we can try to replicate the same outputs later.

- Test run - Technically these are the same as test cases. The difference is that
a test run is created every time we run VirtuAlert, even if we're playing back a
test case. But a test case is a test run that's been frozen into the hash repo and
is believed to be 'good'. 

- Test playlist - A list of test cases to be run. For example, there may be
short playlists for checking individual features, and then a long playlist of
every known test for production releases. Visual Studio calls them playlists, 
so I'm following that convention.

## Create a test case and run it

(Use cases 1 and 3)

    AlertTester \
    --alert-package VirtuAlert-whatever.tar.gz \
    --oni depth-video.oni \
    --numpad key-presses.csv \
    --dynamic-settings dynamic_settings.xml \
    --local-settings VsAlertSettings-local.xml \
    --create-test-case whatever.json

This will create a new test case named 'whatever.json' by running the VirtuAlert
version from VirtuAlert-whatever.tar.gz with the specified input files.

Because use-test-case is not specified, all the input files are required. If
any are missing, AlertTester exits with an error.

    AlertTester --use-test-case whatever.json

This will run the test case we just created. It should pass.

If we just created a test case, we should always see it pass if we immediately 
run that test, because nothing changed on the system. 
If it fails, this is a sign of a bug in AlertTester or non-determinism in VirtuAlert.

## Copy the test case, but update the expected outputs

(Use case 2)

    AlertTester --use-test-case whatever.json --create-test-case whatever2.json

This will create whatever2.json using the same input files as whatever.json,
but recreating the output files.

Check that the input files have the same name and hash. The output files
should have different ones.

    AlertTester --use-test-case whatever2.json

Check that the copied test is self-consistent.

## Copy the test case, but use a new settings file

(Use case 2, variation)

First, prepare a dynamic_settings_2.xml that is different from
dynamic_settings.xml. Change the risk level or something.

    AlertTester \
    --use-test-case whatever.json \
    --dynamic-settings dynamic_settings_2.xml \
    --create-test-case whatever3.json

    AlertTester --use-test-case whatever3.json

We're telling AlertTester to load whatever.json, use a different dynamic
settings file, and create a new test case from the result. This will also
evaluate the test, and it should fail. We can ignore that because we knew
the results would be different.

Then we check that the new test case passes.

## Run a test case with a new version

This is what you'd actually do to run a regression test on a new version of VirtuAlert.
This isn't technically part of the AlertTester testing checklist, it's part of
testing VirtuAlert itself.

    AlertTester \
    --use-test-case whatever.json \
    --alert-package VirtuAlert-new-testing-release.tar.gz

Similar to the above test, we're telling AlertTester to load a known-good test
case, but then swap in the new version of VirtuAlert. If the curl output is
different, then the test will fail.

AlertTester dosen't have a concept of 'better' or 'worse' results, only 'different'.

If the new version catches an alert that the old one missed, or catches it sooner,
or ignores a false positive that the old one alerted for, then the test will 'fail'.

Failure only means that a human should manually review the test data and actual
output files. If it's a real bug, we fix it. If it's an improvement, we can freeze
the test case.

## Freezing a test case

    AlertTester \
	--freeze-test-case whatever.json

This will compute and verify the hashes of the test run JSON and whatever input
and output files it references, then copy them into a hash repo folder controlled
by AlertTester. If the copy is successful, AlertTester will print the hash of
the JSON file, and you can delete the original files or move them.

The freezing could fail for any of these reasons:

1. The JSON is missing
2. The JSON references an input or output file that is missing
3. An input or output file's hash could not be verified
4. The SD card is full

Freezing is idempotent. That is, freezing the same JSON 1, or 2, or 3, or 100 times
results in the same state in the hash repo. The files will be de-duplicated inside 
the hash repo and will not take up extra space.
