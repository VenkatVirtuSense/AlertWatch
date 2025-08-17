# Threat model for VirtuAlert sensors

2019 11Nov 20

https://en.wikipedia.org/wiki/Threat_model

This is for networked security only. This does not address any threats from attackers
who have physical access to an Alert sensor.

## Goals an attacker might have

1. "Bricking" a sensor to make it unusable and waste support time
2. Exfiltrating sensitive information from a sensor
3. Sending fake alert events to waste customer time
4. Suppressing real alert events to cause false negatives
5. Using a sensor as part of a botnet
6. Using a sensor as a foothold to attack other computers on the customer network
7. Exfiltrating PII

## Vectors an attacker might use

Each vector is tagged with the list of goals it could accomplish

1. Accessing the sensor directly over TeamViewer (1, 2, 3, 4, 5, 6)
2. Compromising the notifications server (1, 7)
3. Compromising the config server (None?)
4. Compromising the update server (1)
5. Compromise an update signing key from a developer laptop such as Troy's or Mengyuan's, and use it to push a malicious update (1, 2, 3, 4, 5, 6, 7)
6. Sending HTTPS requests to the notifications server without compromising any VirtuSense computers. (3, 4)
7. Compromising the password / security credentials of a nurse, technician, administrator,
or VirtuSense support member. (1, 7)

## Existing protection against attack vectors

Vector 6 concerns me because it doesn't require any computer to be compromised. Right now 
all the sensors use the same security token to contact the notifications server, so
an attacker who discovers this token in any way can forge fake alert events and possibly forge
"Resume monitoring" events that would cancel out real alerts. (Goals 3 and 4)

Vectors 2, 3, and 4 expose the least attack surface:

The notifications server and update server could brick a sensor temporarily (Goal 1) by 
sending an update command. Even if the update is invalid, the sensor will stop monitoring 
and attempt to install the update until the command is removed. 
This is because the updates are cryptographically signed, but the commands themselves are not.

The software updater in the sensors requires a cryptographic signature from at least one
developer, so even if a malicious update is sent, the sensors should not install it.
So compromising any server does not help achieve goals 2, 3, 4, 5, or 6.

The notifications server stores PII such as the patient's name and date of birth. (Goal 7)

For Vector 1, the sensors have unique diceware passphrases that should have 40 bits of entropy.
(4 words from a dictionary of 1,024+ words) However, the passphrases are all stored in a 
spreadsheet that all VirtuSense employees with Google accounts can access. I think the sensors
are locked to our VirtuSense TeamViewer accounts, but I don't know.

Also for Vector 1, adding a strong root password might not do anything. AlertWatch and VirtuAlert
already run with normal user permissions and can self-update. So Goals 1 through 6 can be
achieved even with normal user permissions immediately after logging into TeamViewer.

## Planned improvements

The offshore team has a plan to have unique, rotating security tokens for each sensor,
which would close Vector 6.

If we required the update commands to be signed, that would prevent Vectors 2 and 4 from 
achieving Goal 1, because the sensors would ignore malicious update commands and continue
monitoring. Unfortunately, this would make it slightly inconvenient for the CSC team to 
issue update commands. They would need a native app similar to the config signer app.

Preventing Vector 2 from achieving Goal 7 is difficult. The PII must be stored in a database
somewhere. All we can do is make it hard for ourselves to access the database. I've heard
of processes that could make it impossible for one person to have full authority over the
database server, but I know nothing about them.

## Actionables

- Implement API key rotation between the sensor and notifications server to close 
Goals 3 and 4 via Vectors 5 and 6
- Require signed update commands to close Goal 1 via Vectors 2 and 4
- Make sure that non-VirtuSense TeamViewer accounts cannot connect to any sensors,
narrowing the surface of Vector 1
- Switch to "2 of N" quorum signatures to close Vector 5
- Require 2-factor login such as TOTP or an HSM to close Vector 7
- Add a passphrase to the update signing key, move it into an HSM to close Vector 5
- Set up auth on the notifications server so that no single developer can have arbitrary
access to the database, closing Goal 7 on Vector 2
- Replace TeamViewer with something we can tighten more to close Vector 1

## Closing Vector 1

We could find a way to run AlertWatch / VirtuAlert as a separate Linux user so that 
logging into TeamViewer does not instantly grant you the same access as VirtuAlert
itself has. 

Then add a strong and unique root password to the sensor, and keep that
offline. It will probably never be used. For the VirtuAlert user, 
set a strong and unique password distinct from the TeamViewer password. 

This still doesn't
protect us from a rogue VirtuSense employee, but it is an extra layer of defense
in case our remote acccess, TeamViewer or otherwise, is compromised.

Since this layer is separate from TeamViewer, it would also resist the cheapest
physical attacks such as plugging a keyboard and monitor into the sensor.
