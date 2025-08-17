# 2019 06Jun 07
# Review of Mengyuan's VirtuAlert code

All the worker threads start in main () in depthStreamReaderMain.cpp
We're using DataSharingBuffer to do producer-consumer queues that can
drop buffers. I already know how these work because we came up with the 
original design.

The DataSharingBuffer requires manual mutex stuff outside of it - I'd
like to get rid of that long-term.

There's about 20 threads.

How can we tell if having more threads than CPU cores incurs overhead?

The curl warmup thread I feel like doesn't need to be a thread.
If we had an event loop like libuv some of these could probably be timers.

Dashcam deleting probably doesn't need to be a thread.

The fore_tracker thread has some expensive CV operations, it might be 
a good candidate for SIMD / GPU accel.

I need to look for a good sampling profiler that can profile VirtuAlert.

Possible refactoring opportunity in the alert generator high-level logic

Alert generator logic might be a good place to do unit testing and documentation.

Maybe replace repeating alert blocking with an "alerting / not alerting" state
machine that the numpad resume clears.
