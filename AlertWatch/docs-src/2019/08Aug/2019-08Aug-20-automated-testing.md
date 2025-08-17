# Automated testing

See the .json file with the same name as this.

For the test manager to launch a test on AlertTester, it will pass the parameters
of the test as shown in this JSON.

There are 5 input parameters and 2 output parameters. All parameters are the SHA256 
hashes of files that AlertTester can download from the test manager. Human-readable
file names are not needed, but could be added as metadata elsewhere, keyed by the
SHA256. 

To improve performance, AlertTester will cache the files based on their hash, to
skip redundant downloads.

The `alert_package` parameter is the hash of a .tar.gz VirtuAlert package that
AlertTester should install and use for this test. It takes less than 1 second to
unpack these files, so just to be safe, we could delete the testing version of
VirtuAlert and unpack it before every test. If the tests are short, we could 
reuse the version by sorting tests in order of `alert_package`. The version
folder for testing should be separate from the normal version folder. I might
put it under ~/VirtuSense/VirtuAlertTesting or something just to make sure it's
a clean folder that can't be mistaken for a production VirtuAlert folder.

The `oni_input` parameter is the hash of a .oni depth video file. Mengyuan said
these are about 80 MB per 5 minutes, or 16 MB per minute. So we can store about
1 hour in 1 GB. If we dedicate 16 GB of the 32 GB SD card to caching .oni files,
then a testing Orbbec can run tests on 16 hours of video data at a time without
downloading anything. I measured the Orbbec's Ethernet port at around 11 MB/s,
so we can also download test data at a rate of 40 seconds of video per 1 second
of downloading. So in theory, a cache isn't even necessary.

The `numpad_input`, `dynamic_settings`, and `alert_settings_local` files are
small and won't present any problem. Since VirtuAlert has to read them from disk,
and since they have the same content-based addressing as everything else, I'll
probably cache them, but it doesn't matter much. They're tiny.

The 2 outputs, `expected_curl_log`, and `expected_timing_log`, are actually
combined into 1 log file in memory when AlertTester evaluates the test results.
Keeping them separate on disk is easier, because the timing log may be used for
other purposes, and it matches the actual output from the test run, `actual_curl_log`
and `actual_timing_log`.

So all 7 of these files will be content-addressed and downloaded from the testing
manager over HTTP on our LAN. We don't really need encryption or passwords since
it isn't leaving the office.

In order to mock this up, I need to write the client as though it's already 
received the testing command JSONs and has all the files cached in a hash repo,
and make sure it unpacks VirtuAlert and runs the tests.
