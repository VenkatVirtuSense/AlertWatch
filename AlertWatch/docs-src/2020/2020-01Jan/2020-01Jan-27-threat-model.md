# Threat model for VirtuAlert sensors

This is an updated version of the document from 2019-11Nov-20.
I want to consider how it will look with the Raspberry Pis which
are slightly different physically from the Orbbecs.

This is what I'd come up with for the original threat model document:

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

## New stuff

The Raspberry Pis have no internal memory, so the SD card in a sense is the sensor.
We could still pull the Astra's serial number. It wouldn't hurt.

It concerns me that the security between the sensors and the servers is pretty flimsy.
They all share the HTTP Basic Auth credentials and they can only tell each other
apart by the serial numbers which are easy to fudge.

### What would be the most bang-for-your-buck thing that an attacker could do right now?

1. Get access to the update or notifications server and send an update command
that forces all sensors down to install an update that doesn't exist.
2. Get access to the shared sensor creds and send a bunch of fake alerts.
3. Get access to a nurse's creds and un-register a bunch of sensors.
4. Call a hospital and pretend to be from VirtuSense.
5. Call VirtuSense and pretend to be from a hospital.

### What's the cost or effort for each of those?

1. For the update server, I think the only valid creds are on my laptop and Mengyuan's.
However, they could also steal the domain name or take over the server using my DigitalOcean
creds. For the notifications server, eventually the updates will be sent from the CSC team,
so they'd need to steal those creds. I worry that they're a weak link in the chain.

2. This is the cheapest. The shared creds must be present on every single sensor and 
they're also in the virtual sensor. Basically anyone with the virtual sensor program can
cause us a ton of shit right now if they wanted.

3. Nurse creds are also going to be hard to protect. Those phones are going to get lost
and stolen and mis-used. We can say it's their responsibility, but if it's too hard to
deal with and the customer unsubscribes, who cares whose fault it really was?

4. Social engineering is a little more expensive. The hospitals and nurses aren't
supposed to have a lot of privilege over the sensors though, so I'm not sure what they 
could really do. Install a phony version of the Android app? 

5. This is probably worse, since VirtuSense has too much non-audited power over the
sensors and servers right now. At least if we build on SecureLink it'll be harder 
to leak remote desktop creds. Assuming the SecureLink server is secure.

### And what result would an attacker get?

1. All VirtuAlert sensors soft-bricked until the problem is resolved. This would be
very embarrassing for the company and probably set our reputation back by years.

2. This is also very risky, and it doesn't even require our servers to be compromised.

3. All sensors in a floor / wing silently fail until the nurses realize what's happened.

4. Pretext for another attack? Using the phones as a botnet to launch a virtual sensor
attack? I'm not sure.

5. Whatever they want if they're very clever. Except for, of course, access to sensors
behind SecureLink, which is supposed to require both our creds and the hospital's
permission.

### And how hard would it be to put out that fire?

1. We can patch it by disabling automatic updates over remote desktop, but that will take
probably 1 person-hour for every 10 sensors, and it is embarrassing that the 
attack itself could only take seconds to execute.

2. We could rotate the API keys manually, again over remote desktop, again about 1 person-hour
per 10 sensors. Depending on how the attacker got the creds, this wouldn't be a 
permanent solution.

3. Ask the nurses to rotate passwords and then re-register all patients. Especially
bad because we can't fix that on our side, and it's a lot of bogus data entry
that will make the customer hate us.

4. No idea

5. Probably not too bad if our team doesn't make any irreversible changes.

### And how much work do we need to prevent this issue?

1. Updates would have to be signed end-to-end by the human at VirtuSense who's
authorizing the update. Just like on the config server. It would be a slight
inconvenience for the CSC team, but it would be a much tougher layer to break
through than passwords alone.

2. Sensors would have to have separate API keys, or generate their own private keys
that can be used to sign heartbeats for the server to verify. I prefer public-key
crypto in every possible case because that means the creds can't be stolen
from the server itself to later impersonate a sensor.

3. We can at least make it easy to roll back changes to admit / discharge
status. If it's not rate-limited it probably should be.

4. No idea how to prevent social engineering.

5. No idea how to prevent social engineering.

### So what do we do?

Looking at these, I think 2 is the worst, 3 is pretty bad, and 1 is kinda bad.

If we have a good way to say "Hey Glen isn't logged into the CSC console from France"
then number 1 isn't that big a deal. We could have the sensors enforce rate-limiting
on installing updates or something, maybe. I could also have the update server
answer a challenge from the sensors before they go down for updates, which would
protect against most of the dumb "I bought your domain from under you" kind of attacks.

2 and 3 are really bad because they don't require any access to our sensors at all,
nor creds to our servers to execute.

I'm kinda bothered that we've been sitting on the API key rotation feature for like
a year and haven't figured out how to implement it. Right now you can take the virtual
sensor program (Or curl) and almost accidentally impersonate any physical sensor.

Can we add something else to protect against that? Maybe the sensor generates a random
shared key on first boot and the notifications server does TOFU? It's not perfect, it's
not what they wanted, but it's something. If the shared key ever changes, that means
that the serial number for the sensor changed, or someone made up a shared key trying
to impersonate us. We can at least use it as a signal to flag that something weird
is going on. If we see two shared keys sending heartbeats for the same serial number,
maybe due to one being a misconfigured virtual sensor, we can ignore the bad one.
