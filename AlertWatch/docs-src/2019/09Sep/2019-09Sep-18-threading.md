# All known threads in VirtuAlert

This document is descriptive, based on the VirtuAlert code as of commit [a87a6e2b89](https://virtusense-dev.com/git/mengyuanl/VirtuAlertOrbbec/src/commit/a87a6e2b89e172470e9d7203a46566afcfd34e0d), on 2019 09Sep 16th.

Names of the thread functions by thread number:

1.  task_stream_reader
2.  task_BG
3.  task_fore_tracking
4.  task_alert_generating
5.  task_messaging
6.  task_show_debug_windows
7.  task_video_recording_alert_log_writing
8.  (unused) task_new_setting_file_checking
9.  task_review_video_recording
10. task_audioPlaying
11. task_alertCurl_uploading
12. task_alertCurl_uploading_fake_warmup
13. task_setting_updating
14. task_raw_data_recording_clip
15. (unused) task_UI
16. task_keyboard
17. task_alert_dashcam_recording
18. task_alert_dashcam_finish
19. task_alert_dashcam_deleting
20. task_violent_audio_alert_log_writing
21. task_chair_alert_generating

Any threads that don't need to do CPU-bound work or call an API
that may block, don't need to be threads.

Even those cases could possibly be put into a thread pool like
the Task system in C#.

## task_BG

Updates the background model every BG_Updating_Cycle_ms

## task_stream_reader

Writes the heartbeat file and reads depth frames from OpenNI.
The heartbeat file shouldn't be written here, because it may
still be updated even if a more important thread has frozen.
OpenNI might be blocking.

## task_fore_tracking

Waits for isNewFrameReaded2, then does foreground tracking. (CPU-bound)
The DataSharingBuffers are not being used as intended, I think.

## task_alert_generating

Waits for isForeTrackingUpdated, then does something.
The heartbeat is also written from here.

## task_violent_generating

This is completely commented out. Please remove it.

## task_chair_alert_generating

Waits for isForeTrackingUpdated2, then does chair detection. (CPU-bound)

## task_violent_audio_alert_log_writing

Waits for violentEventUpdated, then does a couple things
that don't look like they take much time.

## task_video_recording_alert_log_writing

I think this writes the videos that are captured for each
alert event? Might be CPU-bound, then.

## task_messaging



# Other stuff

There's a part where CVS_Frame_Refiner get copied, because it's in a CVS_3D_Projector
that gets copied, which is in a DataSharingBuffer that's being used wrong.

Why is all that happening?
