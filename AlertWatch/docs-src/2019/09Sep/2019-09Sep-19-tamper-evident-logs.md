# Plan for tamper-evident logs

Goals:

1. Have an ace up our sleeve in case we send event log data to a customer
and they purposely make it fall off the back of a truck.

2. NOT a backdoor that would allow us to read or guess contents
of logs we are not allowed to read.

3. Detect, log, and notify if the Orbbec's clock goes funny.
(Would indicate NTP tampering)

Possible implementation:

1. Turn the log file into basically a one-party blockchain with no
proof-of-work.

2. Add the most recent hash of a log entry to the status object
that's reported to the config server.

3. Keep local logs if possible. I think the customers are wrong about 
this, there's precedent for medical devices storing patient data in
their own memory, such as CPAPs and blood glucose meters. I agree
with them that VirtuSense the company does not need that data during
normal operation, but law enforcement should be able to subpoena the
sensor itself. To purposely remove the logging feature and allow the
customer the authority to delete logs at their leisure, is to allow
them to delete evidence of a crime, and is in the same class as the 
"software defeat device" involved in the Volkswagen emissions testing
scandal. 

4. If there is a security concern of someone with physical access to
an Orbbec reading log data from it, we can encrypt the data with
an asymmetric key. The decryption key(s) would be kept offline / 
air-gapped / in cold storage, whatever you wanna call it, with us,
under physical lock and key if we want. Or escrowed between us and
the customers. But removing the logs entirely does not improve
security, it makes it worse.

Risks:

1. The customers will probably object to it.

2. Although the Orbbec cannot decrypt its own logs once written,
an attacker could still take control of the Orbbec, physically or remotely,
and compel it to write false logs.

3. If the the log entries after the last config server report are tampered
with, we cannot detect it. So a premeditated attacker with perfect planning,
will have about 30 seconds, 15 on average, from when an event happens
that they *want* to tamper with, to when the hash reaches our server
and tamper-evidence kicks in. Or of course they could be constantly
falsifying the logs and telling the Orbbec to send us a tape-delayed
version. This is a bit of a long shot, though. If our customers are
doing that, they're trying too hard. I don't want to spend too much
effort protecting the Orbbec from physical tampering, when the big picture
is that they want the logs to *never* be written to disk, which gives them
authority over history.

4. It adds complexity to the AlertWatch code.

5. The customers may specifically object to storing and retrieving an
opaque hash code that could be a liability for them.

We may not need to transmit the entire hash, though I think the entire
hash should be stored.

Since the logs would only be examined deeply if law enforcement asks,
it may suffice to use 32 bits or so.

For it to work perfectly, it should work even if the customer strips
the hashes, we aren't allowed to send any hashes to our own server, and
we aren't allowed to store anything on the Orbbec disk at all. 

I don't think that's possible, though. One of those constraints would
have to be lifted. To form a ledger where the hash of each entry depends
on the hash of all previous entries, we need a hash in every single entry.
That either has to be stored with the client and faithfully reproduced,
or stored on the Orbbec disk where it is inconvenient for them to tamper with
it.
