# VirtuAlert code review plan

## Long-term goals:

1. Find possible bugs
2. Improve performance
3. Enforce consistent style

## Short-term goals

1. (WIP) Write a prescriptive document for C++ code style to be followed.
2. (WIP) Document the multi-threading architecture.

## Mid-term goals

1. Fix the static settings variables.
2. Institute a linter if possible.
3. Add an event loop to consolidate the various threads that
are just acting as timers.
4. If mutexes are a bottleneck, fix them.


