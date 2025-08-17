# Alert config server benchmark

## After adding key_value_pairs table

Dropped to about 350 cps, or about 10,000 sensors. Still on target but a bit disappointing.

I think I can improve it by caching the DB in-memory. There are things we know about the DB
that SQLite itself doesn't know, like that the config_key table will never have rows deleted
and it's safe to caceh it in RAM.

The quantity is also just huge now. 20,000 requests results in a 65 MB database file.

I'm not measuring the DB size directly, so I'm only garbage-collecting rows that are 12 hours
old. There isn't a hard limit on megabytes.

1,000 sensors will reach 20,000 requests in 10 minutes. So 1,000 sensors on a 12-hour GC threshold
will take about 5 GB of disk space.

It's taking me 3,400 bytes to store each heartbeat. But the whole JSON string is only 3,221 bytes!
40% of that is wasted on storing the snapshot ID for every single key-value pair.

So I could cut the DB size to around 3 GB for 12 hours, if I don't need to access individual keys.
Do I need that?

## After adding config_keys table

Dropped to about 450 cps, or 13,500 sensors. Still on target.

Client reported p50, p99, p100 as (1, 5, 193). Which is acceptable.

## Possible sources of error

1. The DigitalOcean droplet server might be slower than my laptop. 
We should spin up another droplet and fire the benchmark at it.

2. The server doesn't measure time accurately because I can't measure time
spent in Hyper / Tokio. However, the client time should be a safe conservative
estimate.

3. I'm not actually putting all the data into the database yet, just some of it.

## Numbers

10,000 heartbeat requests in 20 seconds.

19 MB of RAM to run the server

12 MB of RAM to display the main page in Firefox

The slowest heartbeat measured inside the server was 139 milliseconds.
The 99th percentile was < 1 millisecond.

The main page takes 9 milliseconds to display the first time, and 3 after that.

I ran the test again, with the client also measuring roundtrip times, and got
(1, 5, 105) milliseconds.

It's hitting over 500 connections per second. That sets our upper bound at 15,000 sensors.

After 30,000 heartbeats (I did an extra test run), the database is at 3.4 MB plus
the 4 MB WAL journal. The journal is usually 'fluffier' than the main DB because it
creates a new 4 KB database page for every new commit.

However, this is just measuring the heartbeats, not actually storing all parsed data.

The RAM has gone up to 21 MB after the 2nd test run. That's a little bit worrying.

It stays the same after 2 more test runs. Maybe it was a change in the code?
