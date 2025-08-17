# Plan for cloud configuration of Alert sensors

This supercedes my previous plan.

## Requirements

1. Troy must not be a bottleneck
2. Configurations must be signed on the client side so that we can eventually move to a "2 of n" quorum
3. Since the configuration files are small and we cannot update anything without Internet, 
favor consistency over accessibility in CAP: If the network is down, just don't allow anything.
We error out instead of falling out of sync.
4. The config files must be backed up regularly somehow.
5. The Orbbecs should cache their configs so that a loss or corruption of the config server does
not disrupt normal Alert monitoring.
6. The server has to be reasonably secure.
7. There should be some kind of audit log or even better, an undo option in case someone
hits the wrong thing and the configs go sideways.

## Technical considerations

Troy is not a web developer, so if he writes this, it will probably be some combo of C#, C++, and/or
Rust.

Security is hard.

Web security is really hard.

## Security

Troy knows almost nothing about web security.

But if the config server is accessed through a non-browser application like a C# client,
then we could pretty easily come up with a strong two-factor auth system:

1. A regular password
2. A private key kept on disk with the client

There's a 
