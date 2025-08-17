# QMake amalgamation builds

I'm experimenting with moving the amalgamation builds to QMake.

If it works, it would have these benefits:

- Faster incremental builds than the amalgamation Makefile
- Faster full rebuilds than the normal QMake or Eclipse builds

These will not be used in make-release for the October 2nd release,
but possibly the release after that.

## Determinism

I think it should be possible to make QMake amalgamation builds
that are bit-for-bit deterministic with the existing Makefile.

However, as long as they are deterministic across different computers,
it won't matter. QMake is already deterministic by default, we know this
because AlertWatch is built with QMake and the whole Alert package is
deterministic.

I haven't been able to replicate the Makefile amalgamation builds yet,
because it seems like the location of the source files can break determinism,
at least in debug mode (Probably because of debug symbols), and the two
builds were made in different directories. I will fix this when I come back
to this idea.

## Speed

All builds were done with 'make -j 3'. QMake generates makefiles that
will re-process the QMake project file if necessary. '-j 3' will use 3
of the Orbbec's 4 cores. Using 4 g++ processes at once risks running out of memory.

| Edit                                | QMake amal. | Old amal.  | QMake incremental |
| ----------------------------------- | ----------- | ---------  | ----------------- |
| Full rebuild (debug)                | 2m 30s      | 2m 30s     | (don't care)      |
| Full rebuild                        | **1m 45s**  | **1m 45s** | 3m 21s            |
| Touched CVS_Utils.h                 | **1m 45s**  | **1m 45s** | 2m 38s            |
| Touched CVS_AlertMultiThreading.cpp | 56s         | 1m 45s     | **31s**           |
| Touched xml-node-layers.cpp         | 56s         | 1m 45s     | **6s**            |

The QMake amalgamation build is at least as fast as the old amalgamation build in all
cases. In a full rebuild case they call exactly the same GCC commands, but QMake handles
dependency tracking for us, so in some cases it is able to re-use files that aren't changed.

Almost every file in VirtuAlert depends directly or indirectly on CVS_Utils.h,
so editing this file will incur a full rebuild in all build systems.

The incremental builds are faster if only one file is changed, and nothing else depends
on that file. In cases where 4 or 5 files have to be recompiled, it could go either
way.
