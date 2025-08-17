# The trouble with cloud config

There are two conflicting requirements:

1. The cloud configuration should be easy to design, since it will eventually
be moved to the offshore team.
2. The cloud configuration should be easy to access, since Troy should not
be a bottleneck for it.

Doing things over SSH and SFTP is easy to design, but doing things over HTTPS
is easy to access.

Troy doesn't know how to make secure web apps, and SFTP / SSH are much less convenient.

There might be a compromise: OAuth2. We can put an OAuth2 reverse proxy in front
of a web app. I don't know if this is compatible with the idea of a native C# client that
does the crypto work, or not. 

I do want a native component, because I want it to do the crypto all in the same UI.
Although honestly, that might be less secure. Maybe it's better to make people shell out
to that?

There's another two conflicting requirements:

1. If I make the web app aware of the config schema, it can do useful things like
categorically preventing XML / JSON syntax errors, preventing the serial number from
being set per-hospital, showing a diff history for all known fields, etc.

2. But that also means that the server wouldn't be able to handle new fields without
a software update. It also means that the server's database or whatever will be
more complex.

I think I could compromise by having a "free space" for new fields but discouraging
its use.

But if configurations have to signed on the client side, that means the client has to be
aware of the layering?

# Config server simulation

I've decided that since these things are all very complicated and hard to think about,
I'll make a simulation first.

The simulation will not have any web access, it will just be a self-contained C# applet like
how the original AlertSimulation program was a self-contained client-server pair.

Looking at the requirements I set on the 12th, here's the ones I expect the simulation
to meet before building the production web app:

1. Backups must be feasible.
2. There must be an append-only audit log.
3. Rollbacks must be easy to understand and easy to perform.

The simulation MVP will not have any concept of multiple users or signing, it will be an ideal
single-client case. This follows my typical design approach: Set the bar as low as possible,
clear it, then raise it back to proper height.

Once the MVP has gotten some stakeholder acceptance, I can upgrade it to simulate multiple 
clients and maybe to simulate signing.

The MVP will use a fake subset of the settings. It won't generate valid configs, but it should
get the idea across:

AlertWatch:
1. serial_number: String, per-sensor only
2. vst_alert_heartbeat_timeout: Int
3. show_http_traffic: Bool

VirtuAlert: (I made all these up since the simulate doesn't have to produce real configs)
1. bed_height: Float
2. audio_gain: Float
3. nighttime_hour: Int
4. enable_violent_patient: Bool
