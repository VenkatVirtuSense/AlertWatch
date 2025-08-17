# All known logging in VsAlert

This document is descriptive, based on the AlertWatch code as of
commit [5db5636c2eccac1b65ab61af1c19027bc56d0756](https://virtusense-dev.com/git/troye/AlertWatch/src/commit/5db5636c2eccac1b65ab61af1c19027bc56d0756),
on 2019 09Sep 12th, and the VirtuAlert code as of commit [a87a6e2b89](https://virtusense-dev.com/git/mengyuanl/VirtuAlertOrbbec/src/commit/a87a6e2b89e172470e9d7203a46566afcfd34e0d), on 2019 09Sep 16th.

## VirtuAlert

All of VirtuAlert's logs are in different folders in the root of the
SD card. (`/media/ubuntu/VST_SD/`)

### alertLogs

This appears to have similar event data as curlLog, but it's agnostic of 
curl and HTTP. It logs events like pause, resume, alert, monitoring.
The curl warmups aren't logged here.

It's split into folders by calendar day. Each folder has one file in it.

### Alerts

These are PNG snapshots of each alert event.

They're split into folders by calendar day, then by 24-hours calendar hour.

### curlLog

This log contains all HTTP requests and responses that are sent to the cloud
from VirtuAlert, such as pause and resume events, alerts, warmup events,
and the monitoring events.

It used to be one big file. In the current version it's split into folders by calendar
month, and files by calendar day.

### DashVideos

These are AVI or MP4 videos of all incoming depth data, recorded at a low framerate
and low resolution. They're all in the same folder and VirtuAlert deletes the old
ones after a while. We only have enough space to keep a few days of video on the SD
card, although the switch from MJPEG (in an AVI container) to H.264 (in an MP4 container)
may have improved that.

### localMaxInfoLogs

This is something Shashank added to help debug the chair monitoring mode.
They're text files, split into folders by calendar day and then by 24-hour calendar
hour. I assume they'll be disabled when the chair mode goes into production.

### logs

These are detailed text logs of what's happening on every depth frame. They're in
XML format, and compressed as they're written using GZip. They're split into 
folders by calendar day, then by 24-hour calendar hour. The files are split,
but I'm not sure what the criteria is.

It doesn't look like the old ones are ever deleted.

### TraingSample (sic)

These are PNGs of the depth images for each alert event. They're similar to the
Alerts folder PNGs, but with no text or other metadata burned into them.
They might be 16-bit too. They're supposed to be used to train an AI to catch
false positives.

They're split into folders by calendar day. It doesn't look like the old
ones are ever deleted.

## AlertWatch

AlertWatch currently has no config options to disable logging.

### AlertWatch.log

In `/home/ubuntu/VirtuSense/VirtuAlert`, AlertWatch writes to the file `AlertWatch.log`.

This file is never split or deleted and grows without bound. The code that writes it is
old and it doesn't have much useful information in it. It has events such as when AlertWatch
starts, when VirtuAlert starts and stops, and when the updater starts and stops.

When AlertWatch starts, it writes a bunch of information like the build ID of AlertWatch
and VirtuAlert and the Persee's machine ID into the log. This is nice because if the Persee
is assigned a new serial number or the log file gets moved around, there's no question
of what version of the code was running or what Persee it was running on.

### Delta status logs (alert_watch_logs)

These are written to the SD card, at `/media/ubuntu/VST_SD/alert_watch_logs`.

They're split into folders by calendar month and files by calendar day, 
but old files are never deleted.

Some status fields, such as the AlertWatch uptime, and
system calendar time update on every status tick, so this file has a lot more
detail. There's one line written every 2 seconds, the same as the notifications
heartbeat interval. So we expect 43,200 lines per day. The status object is 
key:value map from strings to strings. If we detect that a key has the same value
as it did on the previous tick, we don't log the duplicate. Every time we open
a new file (Every calendar day at midnight) and every hour, we dump the previous
state so that all fields are written, even if none of them change. This checkpoint
allows us to recover from a partially corrupted log file.

With the delta compression, the logs are still around 2-5 MB per day. So when we get to 
the scale of years of deployment, we'll need to delete the old ones.

The status object is sent to the config server every 30 seconds. The config server
keeps the most recent status in memory and writes it to disk but currently doesn't
log the statuses over time.
