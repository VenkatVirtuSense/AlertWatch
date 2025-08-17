#!/usr/bin/env bash

if [ "$#" -lt 1 ] 2>/dev/null
then
    echo "No args"
    exit 1 # exit the script as no args passed in
fi

# Validate input
if ! [[ $1 =~ ^[0-9]+$ ]]; then
    echo "Invalid input: $1"
    exit 1
fi
if [[ "$1" -lt 0 || "$1" -gt 2 ]]; then
    echo "Valid input range is [0, 2], got $1"
    exit 1
fi

# Remove the prev settings
if [ -e /swapfile ]; then
    sudo swapoff -a
    sudo rm /swapfile
fi
if sudo grep -q "^/swapfile" /etc/fstab; then
    sudo sed -i '/^\/swapfile/d' /etc/fstab
fi

# SWAP_SIZE <= 0 -> remove the swap settings
# SWAP_SIZE > 0 -> set the swap size to $1
if [ "$1" -gt 0 ] 2>/dev/null
then
    SWAP_SIZE=$1
    # Create a swap file
    sudo fallocate -l "${SWAP_SIZE}G" /swapfile
    sudo chmod 600 /swapfile # only root user has read and write permission
    sudo mkswap /swapfile # set up swap area
    sudo swapon /swapfile # mount/enable swap file

    # make the change permanent
    SWAPFILE="/swapfile swap swap defaults 0 0"
    if ! sudo grep -q "^/swapfile" /etc/fstab; then
        echo "$SWAPFILE" | sudo tee -a /etc/fstab
    else
        sudo sed -i "/^\/swapfile/c\\$SWAPFILE" /etc/fstab
    fi

    # Setting Swappiness
    # sudo sysctl vm.swappiness=60
    # echo "vm.swappiness=60" | sudo tee -a /etc/sysctl.conf # make the change permanent
fi
