#!/usr/bin/env bash
# Run with sudo

set -euo pipefail

# Tear down the LVM setup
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
mkfs.ext4 /dev/ubuntu-vg/ubuntu-lv

mount /dev/ubuntu-vg/ubuntu-lv /mnt
pv rootfs.tar.lz4 | lz4 -d -c | tar -C /mnt -x

# Remove per-sensor files from the newly flashed system
pushd /mnt

rm etc/machine-id || true
rm home/vst/VirtuSense/VirtuAlert/ptth_server_local.toml || true

dbus-uuidgen --ensure=etc/machine-id

popd

umount /mnt
sync
