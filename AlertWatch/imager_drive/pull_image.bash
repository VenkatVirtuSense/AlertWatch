#!/usr/bin/env bash

set -euo pipefail

sudo sfdisk -d /dev/nvme0n1 > nvme0n1.parts
sudo pv /dev/nvme0n1p1 | lz4 -c > nvme0n1p1.img.lz4
sudo pv /dev/nvme0n1p2 | lz4 -c > nvme0n1p2.img.lz4
sudo mount -o ro /dev/ubuntu-vg/ubuntu-lv /mnt
sudo tar -C /mnt -c . | pv | lz4 -c > rootfs.tar.lz4
