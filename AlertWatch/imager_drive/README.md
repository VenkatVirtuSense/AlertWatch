(This directory is moving to https://virtusense-dev.com/git/Trisha/nuc_image,
so that AlertWatch's code won't have to be on the imager drives)

# Imager drive

Scripts and small patches that are used to make USB imager drives for imaging
NUCs.

Files ending in ".parts" are partition tables, expressed as text, which
you can get / set through `sfdisk`.

Large files like partition images and rootfs tarballs are referenced by
hash.

When an imager drive is plugged into a Linux system, these files will be
in the "persistence" partition, under the path `rw/home/user/nuc_image`.
