# Cloud config feature

This document prescibes the design of the cloud config feature.

## Why the configs must be signed

I want the config server to have the same security standard as the update
server. The auto-updater will only install updates signed by a secret key
held by a developer in our office. This end-to-end security means that an
attacker who completely controls the update server still cannot force 
bad updates onto the sensors - The server itself is treated as a dumb file
store and is not trusted.

Eventually we are planning to require a "2 of n" signature so that no single
developer can sign a bad update, either.

Since the config server can theoretically control everything the sensor does
by telling it who to take orders from and send notifications to, it should
be held to the same standard.

## Why signing makes it complex

Because the secret key can't go on the config server. If the server can sign
by itself, no extra security is gained.

Storing a secret key on a client system means that normal web applications,
which attempt to load new code every time they run, would not be secure -
If we load the signing app from a compromised config server, then the signing
app might also be compromised. Attempting to sign the signing app just regresses
the problem: Who verifies *that* signature? Something outside the web browser,
which is downloaded ahead of time and trusted.

## Goals

1. Favor Consistency in [CAP](https://en.wikipedia.org/wiki/CAP_theorem)
If anything weird happens, raise it to the user immediately. Don't allow multiple
versions of the config to exist if possible. If the user has no Internet access,
they see nothing. If two users submit conflicting config changes, the first one 
wins and the second one gets an error message. No change is ever silently 
destroyed.

2. Signatures should be completely end-to-end such that an attacker with the server
program's source code and root access to the server VPS itself could not 
break anything.

3. The system should be immune to [replay attacks](https://en.wikipedia.org/wiki/Replay_attack) 
so that an attacker cannot revert a sensor to a previous valid configuration.

## Parties involved / Ideal flow

There are 4 parties involved in the common case, and 6 in rare cases:

1. The sensor
2. The config server
3. The web UI loaded from the config server
4. The signer app installed on the client PC

If two people are trying to edit a sensor's configuration at the same time,
we must also consider the web UI and signer app on their side.

The ideal path looks like this:

1. The sensor reports its status to the config server.
2. The user GETs the sensor status from the config server, creating the web UI.
3. The user clicks "Edit", causing the web UI to launch the signer app.
4. The user edits the config in the signer app, signs it, and pastes it into the web UI.
5. The user clicks "Save" in the web UI, sending the new signed config to the server.
6. The sensor reports its status to the config server.
7. The server replies with the new, signed config. The sensor checks a bunch
of security things and, if they pass, applies the configuration.

## Concurrent edits / merge conflicts

It's possible that two users can be editing the config at the same time.
We can't prevent this. Some version control systems have locks or file
check-outs to prevent this, but that means locks have to broken somehow.
It's easier to allow any number of check-outs but prevent conflicting 
check-ins.

In step 2, the web UI will get some implicit or explicit ID for that version
of the config. A hash of the config text may be sufficient. In step 5, this
ID is sent back to the server. If two users check out the same ID and try to
send back changes, the 2nd one will fail:

- Alice checks out config 1
- Bob checks out config 1
- Alice tries to check in "Change 1 to 2a"
- Server confirms config 2a
- Bob tries to check in "Change 1 to 2b"
- Server rejects it, because the server is on 2a and Bob thought
the server was on 1. Bob will have to reload the page and
try again.

This will only happen on rare occasion when two users unknowingly overlap
their edits, but it must be handled correctly when it does happen.

## Replay attack resistance

Since the sensor does not trust the server, the sensor has to be part of 
the defense against replay attacks. Every time the sensor sends a status
to the server, it will include a nonce, a randomly generated number.
The numbers are random so that they can't be predicted. Any document
that contains the nonce and is signed, must have been signed after the
nonce was generated and published. The nonce is generated somewhere around
Step 1, signed in Step 4, and returned to the sensor in Step 7.

The sensors will remember the last hour or two of nonces. In Step 7,
the sensor must check that the new configuration either has a nonce, or
the hash of a status object containing a nonce, that was generated within
the last hour. If the nonce is too old, then we reject it as a possible 
replay attack. If we accept the new configuration, we invalidate and forget
all nonces older than the current one. No more changes can be made until
the new nonce has propagated to the server and to the editor clients.

## Design overview

I wrote a short simulator program in Rust (about 350 lines of data structures
and 300 lines of tests) to see how these goals could be met.

It turned out like this.

Sensor state:

1. Cloud config layer
2. Status object
3. A list of valid nonces

Server state (per sensor, and everything stored in the DB):

1. Cloud config layer with signature
2. Last config and status report from the sensor
3. Last two configs sent to the sensor

Proposed edit object (Created within the signer app):

1. Hash of old cloud config layer
2. New cloud config layer
3. Nonce from sensor's status report
4. Signature

## Signatures

The signatures are made from a secret key that's generated when the signer app
first runs. The secret key should never leave the hard drive it was generated on.

The public key can be copied freely. The sensors must have the public keys. A
sensor's decision to reject a config edit is final. Optionally, the server should
try to reject invalid signatures before they get to the sensors.

The signature must cover the other 3 data in the proposed edit object.
The old cloud config layer must be covered so that the server can reject
concurrent edits. The new config layer must be covered so that the sensor
can reject configs from attackers. And the nonce from a recent status report
from the same sensor must be covered, to resist replay attacks and other errors.

## Nonces

Nonces are a best-practice for stopping replay attacks. The nonce is a completely
random number. It is not sequential and it is not a hash. 

AlertWatch must generate a new nonce from a CSPRNG every time it reports to the
config server, about every 30 seconds. AlertWatch must keep a list of valid nonces
and expire them in order so that no nonce older than 1 hour is valid. This will
create a rolling window of about 120 nonces, any of which can be used to make
a config edit.

When AlertWatch sees a new config on the server, it will check the signature first.
If the signature is invalid, the config is rejected. If the signature is valid, then
the nonce inside the signed object is compared to the list of valid nonces. If
the nonce is invalid, the config is rejected. If the nonce is valid, the config
is accepted and the list of valid nonces is cleared except for the newest nonce
which has just been sent to the server.

The nonces can't be predicted, because they are completely random. Assuming the CSPRNG
is secure, an attacker cannot generate a valid nonce ahead of time and submit it 
once AlertWatch generates it.

The nonces are never re-used, because AlertWatch invalidates them all as soon as 
any one of them is used. An attacker who is able to replay old edit proposals
would still find them rejected if they can't update the nonce and sign the new
proposal. Because the nonce is inside the signed proposal object, updating the
nonce invalidates the old signature.

## States, warnings, self-checks

A few of these turned up in the simulator design and they should go into 
the implementation at least for debugging:

**Edit states:**

1. Synced
2. Not propagated
3. Propagating
4. Rejected

**Report results:**

1. All good
2. Updated
3. Invalid nonce
4. Invalid signature

These are generated within AlertWatch when it reports to the config server.
They're pretty straightforward and it wouldn't hurt to propagate them to 
the server on the next report, and so on.

**Checkout warnings:**

1. Existing config was rejected

There is only one checkout warning, which will appear if the database has an
edit but the sensor rejected it. This can happen if someone submits an edit
that was checked out too long ago, or if an attack was attempted and rejected.

## Edit states

The server can compute these.

If the last report from the sensor had the same config as the server's database
has, then the state is "Synced". This is the default / steady state.

Else, if the 2nd-to-last config sent from the server to the sensor is the same
as the database, the state is "Rejected". The sensor should have applied the
new config and reported it back by now, and it didn't. We can also detect this
state directly if AlertWatch puts it in the status report.

Else, if the last config sent to the sensor is the same as the database, the
state is "Propagating". A proposed edit has been sent to the sensor, but we
have to get one more report to confirm it.

Else, the state is "Not propagated". The database received the edit, but the
sensor hasn't reported yet, so the sensor can't possibly have applied the
edit.

## Verbs

These are things that change state, implemented as functions in the simulator:

1. Check out
2. Check in
3. Report

These 3 verbs describe all interesting interactions between the sensor and the server,
and the web UI and the server. All other actions take place within one party alone.

### Check out

The web UI checks out the current config from the server. The server may issue
a warning if the config was previously rejected by the sensor.

Checking out doesn't change any state on the server. From the server's perspective,
it's the same as looking at the "sensor details" page. The signer app will create 
an edit proposal object on check-out, but it won't be signed until just before
check-in.

The server sends the signer a JSON object sort of like this:

    {
        "config_alertwatch": "{}",
		"config_virtualert": "</>",
		"sensor_report": {
			// Stuff
		}
	}

### Check in

The signer app signs the edit proposal object and generates a base64 string or something.
The user pastes that into the web UI and submits it.

The server does a first pass at verifying the signature. If it's invalid,
nothing else happens. The web UI gets an "Unauthorized" status code or something.

Then the server checks if the proposal's "Hash of old config" field matches the existing
config in the database. If not, the web UI gets a "Concurrent edit won" error.

The server may optionally reject edits that are made from old nonces. The server can 
do this by passively observing the nonces that AlertWatch reports to it, and keeping
its own nonce window. This will reduce false positives where someone leaves the edit
window open for a few hours and then submits, and the sensor rejects it as a possible
attack. The server's nonce window should be cleared when it receives an edit, except
that the last valid nonce has to be put back in so that multiple edits can happen
between sensor reports.

If all those checks pass, the server updates the signed config in the database.

The data structure is a little more complicated because the signature has to cover
a binary object. Signing JSON as text and embedding the signature is a minefield.

First we generate a JSON object with everything that the signature must cover:

    {
        "old_hash_alertwatch": "deadcafe",
		"old_hash_virtualert": "deadcafe",
		"sensor_nonce": 
		"config_alertwatch": "{}",
		"config_virtualert": "</>"
	}

Then we encode that as UTF-8 binary, encode the UTF-8 as base64, sign it, 
and pack it with the signature:

    {
        "edit_proposal": "base64blahblah==",
		"signature": "deadcafe"
	}

The bottleneck on the size that has to be copy-pasted from the signing app
into the web UI is the new config layers. So as long as the cloud config layers
are kept small, it won't be much of a problem.

The reason the signer can't send the config to the server directly is that the
server doesn't know its own URL. There's a few solutions, each with a downside:

1. Tell the server what its URL is - This is the easiest, just inject it in the docker-compose.yaml file.
2. Guess the URL from Referer (sic) header - Only works if the browser doesn't disable Referer for privacy reasons
3. Make the user copy-paste the URL from the web UI into the signer app
4. Make the web UI send the URL to the server, or make an AJAX call and add the URL after 
it returns - Both require JavaScript on the web UI, which right now is optional.

### Report

Every 30 seconds, AlertWatch reports it current status and config to the server.

The report is an HTTP POST request, so it can be divided into 3 phases:

1. What AlertWatch does before sending the request
2. What the server does after receiving the requests to generate a response
3. What AlertWatch does after receiving a response

In Phase 1, AlertWatch generates a new nonce and put it into its status object.

In Phase 2, the server sets the "2nd to last config sent" field to the "last config sent",
and sets the "last config sent" to whatever AlertWatch sent. This could
also be done as a queue, but there's no need to do that for only 2 items.

Then the server updates the last config and status received from the sensor,
and responds with whatever is in the server database. If the server knows that
the sensor is already synced, this could be elided.

In Phase 3, AlertWatch compares the database config with its current config.
If they're the same, the config is ignored.

If the config is different but AlertWatch can't verify the signature, it rejects the
config as "invalid signature".

If the signature is valid, but the nonce is not, it rejects the config as "invalid nonce".

If all checks pass, AlertWatch updates its config and clears its list of valid nonces.

No matter what happens in Phase 3, AlertWatch adds the most recent nonce to 
the list of valid nonces.

## Tasks:

Required:

1. (DONE) AlertWatch must be able to update its cloud config layer from the server
2. (DONE) The server must send a cloud config layer to AlertWatch, if it detects that
AlertWatch is not on the expected config. (For the first version I'm just always sending it)
3. (DONE) The server must be able to verify that a hash of the old config from the edit
proposal object matches the actual old config. It's okay if this is pretty-printed,
but it's probably better if we can avoid that and treat it as an opaque binary blob.
4. The server must delete old configs from the database after a day or two.
Right now they're just kept for auditing purposes, they aren't read back by any
business logic.
5. The server must remember the last and 2nd to last configs sent to the sensor
(as report responses) so that we can show whether the config propagated successfully.
6. (DONE?) AlertWatch must be able to update the VirtuAlert dynamic settings from the cloud.

Required for security:

1. (DONE) AlertWatch must generate nonces and keep them marked valid in a list for an hour
2. (DONE) AlertWatch must have a keyring for public keys that are allowed to sign configs
3. (DONE) AlertWatch must verify the signature on configs before applying them

Optional for convenience / reducing human error:

1. The server may have its own list of valid nonces to reject invalid edits faster
2. The server may have a keyring for public keys too. Maybe it can be copied
from the the AlertWatch status object?
3. The signer app may expire and close itself after an hour, or however long the
nonce validity window is.
4. (DONE) The signer app should correctly handle multiple instances of itself opening

## Implementation details

I decided not to worry about using protobuf or msgpack because it will add extra dependencies
compared to base64. It would use less bandwidth and be faster to decode and encode,
but since the configurations rarely change, maybe it won't matter.