# Automatic testing

Since it will be hard to work on VirtuAlert until all our branches are merged again,
I thought I would brainstorm about how automatic testing can be set up. Based on this
I can start prioritizing and implementing the parts that will go into AlertTester.
(A program in the AlertWatch repo that's very similar to AlertWatch)

## Bottlenecks

The bottlenecks on testing are going to be:

1. How many minutes of video data can we fit onto each Orbbec?
2. How many minutes do we need to run all the tests?

It's possible that we can perform different tests over the same video.
For instance, a patient falls and someone hits Resume, or a patient falls
and nobody uses the numpad / remote. We may also add the ability to run contiguous
'slices' of data, so we could test individual parts of a long video before testing
the whole video. If we do this, then an Orbbec with an hour of testing data
may actually run unique tests for more than an hour. This could make it non-trivial
to schedule tests when distributing tests among many Orbbecs.

Mengyuan said that she has a 5-minute long .oni file which is 80 MB.
Extrapolating from this, 1 GB is about 62.5 minutes of video, and 16 GB is about 1,000
minutes (16.67 hours) of video. We can reasonably store 16 GB on the existing 32 GB SD cards.

I had previously estimated the Orbbec's Ethernet speed at 11 MB / s. I thought this was
too long to stream .oni files to them, but it's actaully about 41x faster than the
.oni data rate. We could spend 1 minute to download 40 minutes of video into a 700 MB RAM disk, test it,
then discard it. The most-recently-used files could be cached on the SD card.

Anyway, the simplest thing that could possibly work is something like:

1. AlertTester launches and starts polling the test manager. Nothing happens.

2. The test manager wants to start a test run. It divides the workload between all connected
Orbbecs. AlertTester gets a list of video files, in the order we want them tested.

3. AlertTester also gets the name and hash of the VirtuAlert binary package. The testing
Orbbecs don't need to compile VirtuAlert. Since AlertTester takes the place of AlertWatch,
AlertTester doesn't need to self-update. The downside is, AlertTester won't be able to
test AlertWatch. Signing the binary package and data would be overkill - The network connection
between the testing Orbbecs and the test manager shouldn't leave our office anyway.

4. Both the video files and binary package are cached, so in many cases AlertTester won't
have to download anything, and it will begin testing immediately. If the test manager
needs AlertTester to run tests on more video data than we have space for, AlertTester
can LRU evict video files during the test run. If the video files are short enough, then
we can begin doing some of the tests before all the files have been downloaded. AlertTester
will block a test if the file is not available yet. VirtuAlert should never see an incomplete
.oni file.

## Things I need to find out:

1. Will downloading a bunch of .oni files in the background interfere with the tests?
If so, it may be more practical to only download when not testing.

2. Should we make AlertTester or the test manager responsible for verifying the test
results? AlertTester already has the code for it, and I don't feel like rewriting it. I'll
leave it there for now.
