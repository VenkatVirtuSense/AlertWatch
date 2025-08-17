# Regarding H.264 encoding on the Orbbec:

I took a test video based on the pre-recorded data, with the existing recorder. 
It has these stats:

- AVI container
- MJPEG codec
- About 11 MB
- About 110 seconds of real time (from 10:18:26 to 10:20:21)
- 37 seconds of playback time (I think the timestamps are scaled wrong)

I transcoded it to this:

- MP4 container
- H.264 codec
- About 1.2 MB

The transcoding took 4.35 seconds, so I believe it would be about 4% CPU
usage if we did it live. Slightly less since it wouldn't have to decode
the original MJPEG.

Transcoding back to MJPEG again took only 1.65 seconds, so the CPU usage
for MJPEG encoding is clearly lower. Since the framerate and resolution
are so low, I think we could afford H.264.

I also tried WebM, but ffmpeg's webm encoder is incredibly slow.

Re-encoding MJPEG to MJPEG took about 2.1 seconds. This seems to
imply that H.264 is actually faster to decode than MJPEG.

## The advantages if we switch from MJPEG to H.264

1. The files are much smaller because H.264 is an inter-frame
format and MJPEG stores every frame in full. Every transfer
would be 9 times faster, the SD cards would last longer, and
we would have more space on them to either store other data or 
use smaller cards.

    Sensor 0000-0031 is storing about 16 GB of videos right now,
	so that would be reduced to about 2 GB.

2. H.264 in an mp4 container will play back directly in a web
browser. I tested this by running Python's "SimpleHTTPServer"
on my Orbbec and streaming the video to my laptop. Since most
web servers support the Byte-Range headers, we can even seek
and rewind the video arbitrarily, and it will only transfer
the bytes needed for the portion we're watching. This could be
useful for debugging. With the right tunnel setup, it could
also be done on production Orbbecs, with the cloud server acting
as a dumb relay that passes bytes to the viewer as soon as
the Orbbec sends them out.

## Costs 

I'd have to make a wrapper around ffmpeg, since their API
is pretty confusing. We already have a C++ ffmpeg wrapper in
VstBalance, but it's based on an older design. I have a newer
one that's simpler, and I can just copy that one instead.
I'll have to modify it slightly to pass cv::Mat images into it.

Looking at the code I want to copy, I think it would be around
200-300 lines. It might be possible to have someone else do it,
but since I've used ffmpeg before, I think I could do it in a reasonable
time.

VirtuAlert would have to add a runtime dependency to ffmpeg and
libx264. It looks like our production system image already
has these, so no issue there.

The developer Orbbecs would have to install the development
headers and libraries for ffmpeg. Not a big deal.

MJPEGs can seek instantly because every frame is a keyframe.
This only affects playback and it's a minor detail.

As I said above, 4% CPU use instead of 1%.

## Other unrelated things

We should consider YUV444 instead of YUV420 for the pixel format.
The test video had some red text that was almost impossible to read.
This is a typical artifact of chroma subsampling on low-res videos.
Red text on a black background doesn't have enough luma contrast,
and the half-resolution chroma signal makes it blurry. H.264
supports both formats, so we might as well change it if we change
codecs.


