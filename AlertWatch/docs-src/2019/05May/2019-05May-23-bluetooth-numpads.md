# 2019 05May 23rd
# Regarding the BlueTooth numpads

## Models of numpads considered

I looked at a bunch of numpads on Amazon and wanted to meet these 
criteria:

1. The power switch and "connect" buttons must be on the front or top so 
they can be mounted mostly-permanently to the walls of the patient room.

2. The numpad should not autosleep. Many models autosleep after 20 
minutes of inactivity. They're supposed to reconnect when you press any 
key, but in practice I couldn't get any of them to reconnect to the 
Orbbec without a full connect cycle.

The battery power didn't matter much. Replaceable batteries have the 
advantage of less downtime because you can swap batteries and reconnect 
the numpad in under a minute. Also, they produce less waste because only 
the batteries need to be trashed or recycled.

Built-in rechargeables have the advantage that the nurses don't have to 
manage individual batteries. However, they either need long downtime to 
charge, or they need to be mounted somewhere that they can be on the 
charger all the time.

In the end I was not able to find a replaceable-battery numpad that met 
criteria 1 and 2.

I did find a Lekvey rechargeable numpad that met both criteria, but it 
was also sold under the Acedada brand, and one of them did have 
autosleep. The thought of manually waiting 20 minutes to test autosleep 
on a bunch of numpads that all look identical despite having different 
names, made me sad.

## Programmatically connecting to a numpad

This was a struggle but I eventually got to an acceptable solution.
Instead of using Linux's "BlueZ" daemon directly, I used its D-Bus 
interface. Qt has a library that makes it easy to do things over D-Bus, 
so I was using that. I was able to have the fake server send a MAC 
address to the Orbbec, and the Orbbec would connect to the numpad with 
that MAC, if the numpad was in "connecting" mode. The nurse would have 
to hold down a certain key on the numpad for about 5 seconds to do this.

## Hardware issues

The Orbbec's Wifi drops out when it's searching for the Bluetooth 
numpads.

Also, most of the models of numpad won't stay awake forever. That's the 
bigger reason why Bluetooth is on the back burner.
