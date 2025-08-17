# 2019 07Jul 02
# Ideas for cloud configuration

Currently:

1. All configuration comes from the Orbbec's internal memory.
2. If the internal memory has no local configuration, AlertWatch will try to
load it from the SD card. 

Planned:

1. As much configuration as possible comes from the cloud.
2. The only configuration that's authoritative on the Orbbec is the SD card or internal memory,
but not both.

## What is the minimal configuration needed to set up the cloud connection?

1. WiFi credentials

That's probably it. Once we're on WiFi, NTP will give us the calendar time. We already
know our machine ID, so if the config server uses that as a key, it can assign our serial
number instead of the Orbbec having its own authority for the serial number.

The tricky part is, the WiFi credentials will change over time. Somehow, the cloud
must be able to update those on the Orbbec, and the Orbbec must have at least two
writable "slots" for WiFi credentials, so that we can do password rotations without
any interruptions.

I think it's better for the WiFi credentials to be stored on the SD card.

Upsides:

1. All SD cards for a particular deployment are interchangeable.
2. Fixing an Orbbec that's missed a password rotation is as simple as switching out its SD card.

Right now the config files have a cryptographic signature on the SD card that must
be verified before AlertWatch will accept it. If we reconfigure the credentials from
the cloud, the cloud can also send the new crypto signatures. So AlertWatch will still
not have the private signing key, but every time the SD card is written it will be valid.

Speaking of rewrites, we should try to do atomic renames on the SD card so that a power
outage won't leave it in an invalid state.

## On the cloud side

The AlertWatch config heartbeat will send:

1. The hash of the actual configuration (Minus WiFi credentials)

The cloud will compare this to the hash of the expected configuration.
If the hashes differ, the cloud will reply with:

1. The new expected configuration
2. The cryptographic signature of the new configuration

On the cloud side, we need some scripts that can pull out both the actual and expected version.
Since AlertWatch is only sending hashes of its configuration, there are two possibilities:

1. Add a complicated path for the cloud to request the whole configuration from AlertWatch
2. Ignore it, since eventually all AlertWatch instances will be configured from the cloud.

Handling WiFi credentials will be trickier since both the SD card and the cloud
have the authority to change them. These rules should work:

1. The WiFi credentials will be handled separately from all other configuration.
2. Like the expected version number, most of the time the cloud will not send any
expected WiFi configuration. AlertWatch will send the hash of its actual WiFi configuration.
3. If the WiFi configuration is changed on the SD card, this will be apparent in the hash.
4. If the WiFi configuration is changed from the cloud, AlertWatch will write the new configuration
to the SD card.

## Hospital-specific configuration

We might want a way to split up the configuration between sensor-specific (serial number, API key)
and hospital-specific. (bed dimensions, quiet hours, etc.)

I think AlertWatch should be agnostic of this. We can use a script to combine the configs on the
cloud, and only send the combined one, similar to how the Lua SD card config script works.
Sensor-specific takes precedence.

## Shouldn't *we* have an API key?

Yeah, probably. We'll see what happens.

## Big list of all possible configuration options, grouped by category

Needed to bootstrap the cloud connection, stored on the SD card and writable by the cloud:

1. WiFi credentials
2. Maybe a private decryption key for the sensor, if we want to encrypt configs?

Rotates frequently, not stored on disk anywhere, could be retrieved from config server:

1. Notifications endpoint API key

Shipped in the version tarball, overlaid with per-sensor settings from the config server:

1. Bed dimensions
2. Notifications endpoint serial number
3. Quiet hours and audio volume
4. Debugging flags

