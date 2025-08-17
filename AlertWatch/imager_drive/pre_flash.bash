#!/usr/bin/env bash
# Run with sudo

set -euo pipefail

# Tear down the LVM setup
umount /mnt || true
lvchange -a n /dev/ubuntu-vg/ubuntu-lv || true
lvremove /dev/ubuntu-vg/ubuntu-lv || true

sfdisk /dev/nvme0n1 < nvme0n1.parts
sync
partprobe
sync
pv nvme0n1p1.img.lz4 | lz4 -d -c > /dev/nvme0n1p1
pv nvme0n1p2.img.lz4 | lz4 -d -c > /dev/nvme0n1p2
pvcreate /dev/nvme0n1p3 || true
vgcreate ubuntu-vg /dev/nvme0n1p3 || true
lvcreate --extents 100%free ubuntu-vg --name ubuntu-lv
