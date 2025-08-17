Change the settings code to support upcoming changes in DynamicSettings.

1. Add VirtuAlertOrbbec-amal.pro
2. Extract DynamicSettings into its own files.
3. Rename terminateAlert to alert_is_terminating.
4. Add a constructor for DynamicSettings that automatically uses a mutex.
5. Replace a wait () and sleep_for () pair with wait_for ().
6. Remove CVS_AudioPlayer::audioFilePath.
7. XML settings files are now only read and parsed once.
8. Generalize XML setting layering code to support any number of layers.
9. Extract XML layering into its own files.
10. Extract structures that don't depend on OpenCV into CVS_struct_2.h.

## 1 - QMake amalgamation builds

This is a compromise between the incremental build systems like QMake and Eclipse,
and the amalgamation Makefile. It's a regular QMake build but instead of building
every file separately, we build the amalgamation files.

For full rebuilds, it builds as fast as the old amalgamation build, which is
about twice as fast as a normal QMake incremental build.

For incremental builds, it's about twice as fast as the old amalgamation build,
because the old amalgamation build always does a full rebuild. 

If you're only changing a single .cpp file it doesn't improve anything, but if 
you have to change a lot of files, the minutes will add up.

See [the benchmark](https://virtusense-dev.com/git/troye/AlertWatch/src/branch/dev/AlertWatch/docs-src/2019/09Sep/2019-09Sep-27-qmake-amalgamation-builds.md)
in the AlertWatch docs folder for numbers. Everything was done with 3 compiler
processes. (`make -j 3`)

## 2, 9, 10 - Extract DynamicSettings, XML layering code, and some structs to their own files

This is part of an ongoing process to make incremental builds (including the
new QMake amalgamation build) faster.

In short: Don't add anything new to CVS_Utils.h.

Because C and C++ have to re-load and re-parse header files for each compilation
unit, build systems slow down if a header file is imported into many compilation
units. Splitting up files means that the build system won't have to rebuild 
files as often.

As an example, suppose CVS_whatever.cpp includes CVS_Utils.h, so that it can use
function_a. 

That menas CVS_whatever.cpp has to be rebuilt every time CVS_Utils.h changes, 
even if we didn't change function_a at all. Since CVS_Utils.h is indirectly included
in almost every compilation unit, that means the incremental builds are nearly
doing a full rebuild every time we touch CVS_Utils.h.

The amalgamation builds are less impacted by this problem, but splitting apart
files will help them too.

## 3 - Rename terminateAlert

I thought terminateAlert was the function you call to terminate Alert.

It turns out it's not. So I changed the name.

## 5 - Replace wait () and sleep_for () with wait_for ()

wait_for () is a function that will half-wait on a condition variable - 
We can set a timeout and tell the thread to wake up even if the condition
is not notified.

This will make the "Sleep for a minute and do something" threads exit faster,
because they don't have to choose between sleeping and waiting for Alert to
terminate: They'll be doing both at once.

## 6 - Remove CVS_AudioPlayer::audioFilePath

It wasn't being used, we were already referencing the settings object
directly.

Removing these static member variables from classes is a step towards
removing the global static settings objects entirely. That's going
to be a big change that happens gradually, probably one settings class
at a time.

## 7 - XML settings files are now only parsed once

I thought I fixed this last time I changed the settings system,
but I guess I didn't.

It looked like, in the debugger, we were loading the XML files once
for each compilation unit - 5 times in the amalgamation builds,
and over 30 times in the incremental builds. 

This is fixed now - I use a singleton that's lazy-initialized the
first time a settings object tries to construct itself.

It's ugly, but it's a step towards fixing the settings entirely.

## 8 - Generalize XML layering to support any number of layers

Previously there were two layers, versioned and per-sensor. (AKA local)

DynamicSettings is going to have three layers, and its may prioritize
them differently, so I'm just ditching the names - It's just a vector
of layers now.

This was necessary to share the same XML parsing code between DynamicSettings
and the other settings classes.


