# Regarding the new signature format for AlertWatch auto-updates

## Questions to answer:

- What does the security model look like?
- What reads the signatures?
- How are keys managed?
- Who creates the signatures?
- How does this relate to the old signature format?
- What about key expiration / revocation?
- What will our testing checklist look like?

## Answers

Our security model looks like this:

The "ubuntu" user can write anything to disk, and anyone can put in an SD card
and copy stuff from it and make it +x. Our physical security is really weak
and we regularly remote-control the Orbbecs.

So the security boundary is the network. We download the file and its signature,
and if the signature fails, we delete them both.

But if a file is either placed there by "ubuntu" or a previous run of the updater,
it's already trusted.

Here are the risks we want to address with the new signatures:

1. A rogue employee tries to push a malicious update
2. A rogue employee tries to stop a normal update
3. An attacker compromises the update server and tries to push a malicious update
4. An attacker compromises the signing key of one developer

The signatures are only read by the auto-updater script, "updater.bash".
They aren't required in order to do manual updates or even to flip the symlink
to a previously unpacked version. We could manually check the signatures if we 
really want.

The three kinds of data involved are like this: (This part is the same as all other
public-key crypto)

**Secret keys**

These should be generated on one computer and never leave there.
In this case, the secret keys should not leave our dev Orbbecs. In the future,
I want to upgrade this to keep the secret key on a hardware crypto key.

**Public keys**

These can go anywhere. A public key can be used to verify a signature.
The verifying party (The auto-updater running on the Orbbec) must
never know the secret key. The public key is used as the public identity
of the secret key.

**Signatures**

A signature is specific to the hash of a given file and the secret key
that generated it. Changing the hash of the signed file or changing the
secret key would yield a different signature. If two secret keys are
different, they cannot generate the same signatu

How do they interact?

Secret keys can generate signatures. A secret key can generate a public key.
The public key can be used to verify signatures. Each signature is tied
to the file it's signing, so you can't paste a signature from Alert-v1
onto Alert-v2 and have it pass.

Guessing a secret key given only the public key is mathematically difficult.

As an implementation detail, libsodium puts the public key inside the secret key
so that it's easy to retrieve the public key.

What about key management?

Secret keys are generated on the dev Orbbec. In the future we'll move them to
more secure hardware, probably a Yubikey or similar.

Secret keys are not *supposed* to leave the medium they're generated on.
Since they're just regular files, it's trivial to accidentally violate this
for any PC. Hardware keys enforce this in hardware: You can import a secret key
into the key, and you can sign with it, but it will never export the key back
out to a computer.

Since the updater will allow a signature with some keys missing, key rotation
should be easy: We just need to stagger the rotations so that whoever's making
a new key can put their public key into the release and have the other 2 or 3 
devs sign off on it.

Who creates the signatures?

1 or 2 people out of Troy, Mengyuan, Shashank, Hithesh, and maybe Jyothsna.

The signatures are not secret, and if we have deterministic builds then our process
would look like this:

1. Everyone agrees on the Git commits that are going into the release.

2. Everyone reviews the code to whatever extent they like.

3. Everyone builds the code using make-release-2.bash.

4. Everyone checks the SHA256 sum they got for the tarball. 
If they don't all match, then the build is not deterministic, or someone is using
a different version of make-release, or someone tried to tamper with the build.
(Unlikely)

5. Once the build is fixed and everyone has the same SHA256, everyone signs
it individually. Secret keys must never leave the Orbbecs that generated them.
The tarballs shouldn't be passed between developers, because that might lead to
signing someone else's release, which could allow them to tamper with the release.

6. Finally, once everyone has signed it, one person combines the signatures
from everyone else and puts the signed tarball on the SFTP server.

How does this relate to the old format?

It's backwards-compatible. There will be a transition period where tarballs are signed
with both methods, and eventually we'll move entirely to the new format.

It's compatible because the old format only read the first 64 bytes of the signature,
so I just told the new verify function to skip over those first 64 bytes.

Only one function is used when verifying - If the file is 64 bytes long, it must
pass the old verify function. If it's longer, it must pass the new one. There's
no "and" or "or" involved.

What about key revocation / expiration?

Those are hard. We could get a decent clock on the Orbbecs by doing max (system time, FS last write time),
and then we could have the keys expire after a year or something. Orbbecs that are offline for too
long would need to be re-keyed before they could be updated. I think the offshore team has a
similar setup for the API keys. Maybe we can have some more-secure master key that's able to override 
that. Either an airgapped PC, or a Yubikey.

**Testing checklist**

Assume there's the old keypair, and keypairs A, B, and C.

Take 2 different files, tarball-v1 and tarball-v2.

**Signatures that should fail on both old and new updaters**

1. An empty file
2. 1 random bytes
3. 1 null byte (\0)
4. 32 random bytes
5. 63 random bytes
6. 64 random bytes
7. 65 random bytes
8. The first 63 bytes of a valid signature
9. A valid old signature with one extra byte prepended to the beginning.
10. A valid old signature from the other file (e.g. v1's sig on v2's tarball)
11. A valid old signature from the wrong key
12. No file
13. The 64-byte placeholder text followed by an incorrect new signature for a key that's in the keyring
14. The 64-byte placeholder text followed by a correct new signature for a key that isn't in the keyring

**Signatures that should pass the old updater but fail on the new one**

Generate a valid old signature, with this added at the end:

1. One extra byte
2. 64 random bytes
3. Invalid JSON, e.g. "{{{"
4. Valid JSON with the wrong schema, e.g. "[]"
5. Valid JSON with the wrong version number
6. Version number isn't a string, e.g. '{"version": []}'
7. Valid version with no signature field in it
8. Signature field isn't an object, e.g. '{"version": "2019-07-19", signatures: []}'
9. Signatures object is empty, e.g. '{"version": "2019-07-19", signatures: {}}'
10. Valid version but pubkey A has signature B
11. Pubkey A has valid signature A but pubkey B has an invalid signature

Cases 10 and 11 aren't implemented yet because I need to extract the keyring to a config file first.

**Signatures that should fail the old updater but pass the new one**

Add a valid new signature after the end of each of these:

1. 64 random bytes
2. A valid old signature for the wrong file
3. A valid old signature from the wrong key

**Signatures that should pass both updaters**

1. Any valid old signature

TODO: Finish this
