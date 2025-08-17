# 2019 05May 31
# Regarding system images for the Orbbecs

I've decided to use AndroidTool for now, even though I don't like it.
There isn't a clear route from a new Orbbec to a working Orbbec
otherwise.

For the system images I want something like Dockerfiles so I don't
have to copy around these huge images and mount them to make everything
work.

I'm using an image that I think worked at one point, and converting the
linux-rootfs of that image into a tarball. Tars can be used without
mounting them, and I want to have a file-level image.

Then I can have a process that will create a blank rootfs ext4 image,
layer tarballs into it, and then package it into a Rockchip image
that we can flash.

Once that process is set up I should be able to iterate faster because
I'll be dealing with files and not block devices.

I also want to have a special case in AlertWatch to let it set up
the serial number during first-time setup.

My goal for the next week or so is to get to a state where I can take
an Orbbec out of the box, have the air-gapped laptop flash our image 
onto it, then reboot it and use the mock server to assign its initial
serial number. (and, in the future, API key)

I think the following features can exist in this process:

1. No double-flashing
2. No need to plug keyboard, mouse, or monitor into the Orbbec,
   making it fairly hands-off
3. Images are easy for us to edit if we want to integrate a newer
   Alert or something
4. Something else good goes here

Baking the image on my Orbbec takes about 23 minutes. Some of that is
because of a file copy I might be able to elide later, but it's also
not including the time I'd need to transcode the tarball to an ext4
image, once I go ahead with that idea.

Flashing the image to an Orbbec takes about 12 minutes.

After flashing, the Orbbec does come up properly and AlertWatch runs.

The following issues for the image / process remain:

1. Turn off software updates
2. Get our wifi credentials in there somewhere
3. Bake the image from the tarball and do some layering stuff
4. Put a newer version of Alert
5. Maybe make the desktop something else

Building the rootfs image from a single tarball layer takes
about 4 minutes. Time to see if it works.

Baking the Rockchip image takes another 15 minutes after building the
rootfs, totalling somewhere around 20 minutes total. This is longer
than I'd like but building an entire flashable image is expected to be
rare.

The tar roundtrip worked. I'm going to go ahead and break down the image
into layers as planned to make it easier to customize. 

I need to start versioning the scripts that control all this.

Building the "base.tar.gz" from everything in the image takes about 10 
minutes.

Extracting base.tar.gz onto a new image takes about 3m32s.
It's almost the same if I make a 'checkpoint' image that already has base.tar.gz extracted
onto it. Am I being capped by the Orbbec's USB port? USB 2 is supposed to hit around 48 MB/s, right?
Is the disk slow to copy within the filesystem because of seek time?

I was wrong, the bottleneck is mostly on the Orbbec. It's a slow chip with a USB 2 port.
It peaks around 10 MB/s on the same external hard drive where the flashing laptop
can hit 80 MB/s. Having an SSD will make file transfers more convenient, but it
won't make the Orbbec faster.

So I want to move more of the build process onto the flashing laptop.
I can move the "make-image-from-tar-layers.bash" script onto there, if I set up a VM
on it and give it passthrough access to the drive, or if I get a userspace ext4 driver
somehow?
