# Plan for a VsAlert Raspberry Pi system image

## Constraints

1. We can't modify the filesystems from within Windows
2. It takes about 2 minutes to write 500 MB of data to an SD card
3. The CoW mount _might_ work if I had a Linux box to run it on.
4. I don't want to use an Orbbec for generic Linux work, it seems wasteful.
Also they're really weak.
5. I can only tell if an image is really going to work if I put it into the RPi.
6. ext4 doesn't have online shrink, but I can shrink it from another Linux machine.
It probably has to be a physical one, unless I can have Linux pass the whole 
card through. But if I could do that, why not just mount the FS read-only
and tarpipe everything out?

## Building blocks

Image --> tar

Mount the image in a Linux system and put everything into a tar file.

Tar --> image

Make a new filesystem image and untar files into it. The new image will
have nice big zero blocks in the unused areas.

This can be done multiple times to layer many tarballs into one image.

Clone image

Can be done on Windows or Linux. Just copy the image file.
It would be faster with the CoW tool, but I don't want to depend on that yet.

## General plan

The Raspbian Lite image is about 450 MB. It has no desktop.

It has a small FAT32 boot partition and then the rootfs is ext4.
Presumably the FAT32 is so that it doesn't have to boot from ext4.
No biggie.

On first boot, the ext4 rootfs is expanded in-place and then the RPi
reboots, similar to the Orbbec. The Orbbec doesn't need a reboot, but no
big deal again.

It takes something like 15 minutes to flash an Orbbec with a 3 GB image.
5 minutes per GB. The RPis will be about the same speed, it seems like.

My plan is to iteratively flash it, boot the RPi from it, make changes,
then make a new image containing the changes.

The crappy part is, reading or writing an image to the SD card is 
incredibly slow. At 2 minutes per 500 MB, imaging the whole SD card
takes something like an hour.

It's too bad I can't boot from a network image or something.

It takes 10.5 seconds to tar the boot partition into an image on my 2.5 inch system image drive.

It takes 3 minutes, 41 seconds to tar the root partition.

## Checklist to blank an SD card, partition it, and untar into it

1. Stick it an Orbbec (or any Linux computer. VM passthrough is hard)

2. Make sure there's nothing important on it

3. Unmount all its partitions

4. Do "sudo parted /dev/mmc____" and fill in the blank for the block device. On Orbbec
the SD card will always be /dev/mmcblk1. (internal memory is mmcblk0. Be careful.)

5. Blow away the partitions with "rm 2" "rm 1" for whatever partitions are on there.
It will be difficult to recover the SD card after this step.

At this point you should have a blank card in GPT format and no partitions.

6. Back out of parted for a second. Use "dd" to copy the first 4 MB of the bootloader
magic into the beginning of the SD card.

6. Go back into parted. Do "mkpart". You should still be in GNU parted. 
Put "boot", "fat32", "4194304B", and "272629759B" for the name, format, start, and end respectively.

7. Do "mkpart" and put "root", "ext4", "272629760B", "100%".

8. That doesn't actually make the filesystem so do "sudo mkfs.fat /dev/mmcblk_p1"
and "sudo mkfs.ext4 /dev/mmcblk_p2".

9. Mount the partitions somewhere useful. Such as "sudo mount /dev/mmcblk_p1 rpi-boot"
and "sudo mount /dev/mmcblk_p2 rpi-root".

10. Change dir into rpi-boot, and do "sudo tar -xvf boot.tar.gz" or whatever you called
the tarball. This only takes 2 seconds??

11. Same for rpi-root. This takes 1 minute 32 seconds.

12. Back out of the mount, umount everything, and do "sync".

13. Stick it in the RPi and figure out why it won't boot.

## Possibilities

We can have a process like this:

1. Take a blank SD card
2. Use the QuickFormat program to make it a bootable RPi cardn
3. Use some other Windows program to write configs into the FAT32 /boot partition

Resulting in stuff like the WiFi and SecureLink servers being configured even before the first boot.

## Plan for 2020 01Jan 30

Do a delta of the Raspbian filesystem before and after first boot. I'd like to keep their
expansion behavior since I don't know what triggers it. On Orbbec we were able to keep 
that behavior and it made the flashing a lot faster. In the RPi's case it will make the SD
quick formatting simpler.

Depending on that, figure out how I can make an arbitrary, heavily-changed filesystem into
a minimized "pre-first-boot" image.

Make a script that converts the 3 files (boot magic, boot tarball, root tarball) into an image.

Make a script that converts an arbitrary read-only, mounted rootfs into a pre-first-boot
image.

The SHA256 of the 4 MB boot space is 42936160355f8875c128bd54bb0cde4dfe65c0b37e9bafdcf757603bb89b02b2
_after_ first boot.

However the first 4 MB of the disk image is dab75b72a22b14ed133ff0eab07a29cef8b5ca8202b97af9e567cb2d3e656e3e.

It's the same if it's pre-first-boot. So check on that after the VsBalance crap is done.


