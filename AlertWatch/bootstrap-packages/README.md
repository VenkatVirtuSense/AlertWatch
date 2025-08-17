# Bootstrap packages

Bootstrap packages put Alert onto a Linux system that doesn't have an
existing Alert install.

## How to install

To install a bootstrap package:

1. Copy the bootstrap tarball (For NUC, bootstrap-nuc.tar.gz) into $HOME. (For NUC, /home/vst/)
2. Unpack it with tar: `tar -xvf bootstrap-nuc.tar.gz`
3. Run the first-time install script: `./install-bootstrap.bash`

If the package was already installed, installing it a second time may
flip the installed version of Alert or reset the system's local configuration,
but won't cause serious damage.

## Explanation

A system will go through these states as it's built:

1. New-from-box
2. Has Linux
3. Zygote
4. Has Alert
5. Configured

"New-from-box" is whatever the vendor normally puts on the system, like
Windows for NUCs or Android for Persees.

"Has Linux" means that Linux is installed and we can do the rest with
on-system scripts instead of LiveUSB environments or flashing tools.

"Zygote" is whatever we can share with the vendor, like an Ubuntu image with
all our dependencies installed, but without Alert executables.

"Has Alert" means the system has Alert but has no identity. It may have a
default serial number such as 00000000.

"Configured" means the system has a valid and unique serial number, and
TeamViewer is configured if needed.

Different images and packages can move a system up to different states.
Bootstrap packages always run inside the installed Linux environment on the
system itself.

For Persee:

- 2019 / 2020 system images: Move from any state to "Has Alert".
- 2021 zygote system images: Move from any state to "Zygote".
- 2021 bootstrap packages: Move from "Zygote" to "Has Alert".

The Persee system images are flashed onto Persees with a MicroUSB cable,
a paper clip, and the AndroidTool flashing software. It's very slow for
some reason.

For NUC:

- 2020 / 2021 bootstrap packages: Move from "Has Linux" to "Has Alert".
- 2021 system images: Move from any state to "Has Alert".

The NUC system images are flashed with a custom Debian LiveUSB and some Bash
scripts. It seems to be faster than Acronis, because it ignores free space.
