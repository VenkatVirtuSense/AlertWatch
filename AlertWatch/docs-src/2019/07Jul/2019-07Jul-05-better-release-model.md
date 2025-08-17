# 2019 07Jul 05th
# Towards a better way of making VirtuAlert releases

## Overview

These steps are needed, in no particular order:

1. Change AlertWatch so that it can verify multiple cryptographic signatures instead of just one.

2. Switch to a 'quorum' model where me (Troy), Mengyuan, and Hithesh each hold a private key, 
and the updater will accept an update signed by any 2 of us. 
This will make it possible for AlertWatch to update even if 1 of us is absent for any reason.
(Vacation, sick, asleep, camping, etc.)

    2b. Give Mengyuan and Hitesh both access to the update server's SFTP endpoint.
	Letting 3 people have write access to the same filesystem is tricky, but at least the
    crypto signatures will prevent anything really bad from happening accidentally.

3. Switch to a more 'distributed' version number system for Alert releases.
Semantic versioning is fine for libraries, but it doesn't add much value for us, and 
it has a human factor.

4. Enact deterministic builds on our 3 dev Orbbecs. (Or 2, if it's just Troy and Mengyuan, and
give Hithesh the ability to rubber-stamp either of our releases by signing with his private key)

5. Set up a cross compilation environment for VirtuAlert that can run inside a Docker container,
either in VirtualBox on any host dev machine, or on a CI server.

The best order for this is probably actually 1, 3, 2b, 4, 2, 5. 

After Steps 1, 3, and 2b are complete, Troy is no longer a bottleneck on making releases, 
although Mengyuan will need to know how to build AlertWatch and run make-release.bash.

Steps 2 and 5 will take the longest and provide the least marginal value. Between Steps 4 and 2,
allow the updater to use "Any 1 of 3 signatures" until we've made a few releases and are confident
in the human factors involved in this process.

## Long-term goals / advantages

- The absence of 1 person cannot stop us from making a release if we need to, see [Bus Factor](https://en.wikipedia.org/wiki/Bus_factor)

- The signature of 1 person alone cannot validate a malicious release, see [Two-man rule](https://en.wikipedia.org/wiki/Two-man_rule)

- Rotating crypto keys is easier since we can just have 2 people sign a release that replaces
the 3rd key. We can even have our keys expire every 90 days to mitigate attacks or mistakes
where keys are leaked without our knowledge. 
[Let's Encrypt](https://letsencrypt.org/2015/11/09/why-90-days.html) 
uses 90-day certificates for this reason.

- We can make an autonomous CI server responsible for automated testing and maybe have it
automatically build releases whenever we push to our master branches

- [Deterministic builds](https://en.wikipedia.org/wiki/Reproducible_builds) 
would allow us to verify the CI server's builds and each other's builds, and 
it would prevent any attack or mistake where the binary update doesn't match the source
code that was checked into Git.

- A distributed version number will prevent confusion if one group of people makes a release
without telilng another group. The release script will generate the version number, and
it will be based on the content of the release package, so the numbers would only collide
if they are actually the same release, and there won't be any question of what number a release
"should" be. The downside is that the numbers will be mostly meaningless.

- As more programmers get involved, having this deterministic infrastructure in place will
make it easier for everyone to contribute without anyone becoming a bottleneck. If the build times
get long, then cross-compiling in a VM or CI server could be much faster than compiling 
directly on the Orbbecs.

## Implementation

### Step 1

The .sig file is opaque to the update server and the updater script, so it should be fine
to replace it with, say, a JSON file that contains a list of signatures, with each signature
being base64 encodings of the public key and the signature itself.

AlertWatch will probably need some way to guess which type of signature it is, during the 
changeover period. After a while we can drop the old signature format.

AlertWatch will ship with the list of valid public keys in its version folder. I don't intend
to have a per-sensor override for this, since anyone who can write to the per-sensor config
can also run updates manually and ignore the crypto. Signatures with unknown public keys 
should be ignored.

I can complete this step by itself without breaking anything.

### Step 2

This step will make more sense after Steps 3 and 4 are done. It can be completed without them,
but the full security advantages will only be obvious once Steps 1, 2, and 4 are complete.
Steps 3 and 5 are optional, but they'll make it a lot simpler to work with. 

All I would do is somehow give Mengyuan and Hithesh an applet that can sign a package, or 
its hash maybe, if I give them the binary package. It's only a marginal improvement on security,
since the binary doesn't necessarily match the source, but it does mean at least one other person
is aware that a release is being signed.

I would leave the keyring in an "Any 1 of 3" configuration for some time until everything
settles, and then at some point it would be changed to "Any 2 of 3". For the updater, that
change is one config number, but for our business processes, it's a huge decision. That means
if 2 people are absent, a release does not happen. That means I can't push an emergency update
unless either Mengyuan or Hithesh are available. We can go back to "Any 1 of 3", but only if
2 of 3 approve it, or if we manually override it through remote desktop.

This is probably something that will require serious discussion before we throw the switch on it.

### Step 3

Semantic versioning isn't doing much for us.

To make an easy distributed version number system, we could do this:

"v2019-07Jul-05_aabbccdd"

A date stamp followed by hexadecimal digits of a truncated hash of the package contents.

The date stamp makes it mostly human-readable. 

8 digits of hex is 32 bits, which I think means we can make 65,536 releases on the same day 
before we have a 50/50 chance of accidentally coming up with the same digits.

It's longer than the semantic versioning, but the date has more meaning, it doesn't
require any human thought to generate, and it's not as long or meaningless as the full Git hash.

The release script should check that the date is in 2019 or after, in case we're building
on an Orbbec without NTP by accident.

There's an issue here, which has already come up before - The version tarball packages contain
their own names. This is so that they can always be extracted from the VirtuAlert directory
itself, which makes manual updates much easier. But it means that the name can't depend on 
the contents of the tarball itself. It could depend on the contents of some files within the
tarball, but I'm not sure how that would work, and how we would then verify it.

That also means that building the exact same code and assets on two different days would
result in different tarballs, because of the date code. So I think the version number has to
come out of the tarball somehow.

The simplest way is to replace, e.g., "versions/v1.0.0" inside the tarball with 
"versions/extracted" or something else well-known and constant. This will be non-destructive
if we accidentally try to use the old extraction method, and the automatic updater can somehow 
detect this and move it to "versions/v1.0.0" after extraction.

This will mean a "flag day" changeover for the updater - Suppose v1.0.0 has the normal packaging
support and is packaged normally, and v3.0.0 has the new packaging support and is itself packaged
the new way. There must be an intermediate v2.0.0 that has the new packaging support but is itself
packaged the old way. All old versions must pass through v2.0.0 to upgrade to any future version.

That sounds like a huge annoyance and I'd like to think of a way to avoid it if possible.

With that out of the way, the hash of the entire tarball is deterministic once again, and we
can just use the truncated SHA256 to produce hex digits for the version name. This is nice
because now the name matches the contents.

### Step 4

I think the builds are mostly deterministic already. If all the assets are checked into
Git, and we're all using that same version of GCC, it's straightforward. I think the version
name issue mentioned above is the only thing preventing the tarballs from already being
deterministic.

Part of Step 4 should be building the release binaries from scratch, every time, in a clean
working directory, given only the Git commits. If we can get that working, we're basically
halfway to determinism. Today I extracted "make-dev-release.bash" from "make-release.bash",
which will allow the dev releases to be frequent and informal, and the full releases to have
many more automated checks that can take a long time, because most releases will no longer be
full releases.

Instead of taking a version name (Those will be machine-generated, see Step 3), the make-release
script will take the Git commits (or tree-ishes) of VirtuAlert and AlertWatch that 
we want to form the release. It will check them out from the local repo into a working directory,
(Maybe using git-archive to avoid copying the whole .git folder?), build them from scratch,
and run any automated tests we have prepared.

This will eliminate a tricky point in the current make-release.bash where I have to pause my
work on the dev branch in order to check out master and prepare for a release.

There will be some changeover involved - We probably want to build a release with the version
of make-release that was in that same commit, but this means that make-release has to be
in a well-known places, and the new build method won't be able to call back into the old
method.

Once we have both Step 2 and Step 4 in place, the release process can get even more secure:
Instead of the "second person" blindly trusting the binaries from the person making the release,
the second person should now pull the code from the Git server, review the diff, build it on 
their own Orbbec, sign it on their own Orbbec, and then compare the hashes. If the hashes
don't match, either the builds aren't deterministic or one person is trying to sneak something
in. If the signature is made for the wrong hash, then it won't be valid, and the updater
won't accept it.

### Step 5

This is another just-for-comfort step. Cross compiling could theoretically make building
and testing much faster, if an x64 chip can emulate ARM faster than the Orbbec can run ARM
natively. If we can reach bit-determinism between x64 and ARM builds, then most of the
day-to-day integration testing can be done on x64, and we can reserve ARM for formal releases.

If emulation isn't practical, maybe we can set up a Docker container or VM on some beefy ARM
server. I think Amazon has some, and there's a new Raspberry Pi out soon. 

## Potential issues

- If we make the key pairs expire every 90 days, and the keys are fixed in AlertWatch's version
folder at release, then there won't be a direct upgrade path from a very old version to a newer
version. We could keep the old keys around indefinitely, since only old versions of AlertWatch
will trust them. We could also update the keyring separately, but that sounds annoying. This
issue will have some interaction with Alert's release schedule.

    If each keyring was available on the update server, separate from the update tarballs,
	and signed by keys from the previous keyring, then we wouldn't need to keep the private
	keys around indefinitely - An old version of VirtuAlert would start at the newest keyring
	and seek backwards until it found a signature it trusted, then verify signatures forwards
	until it verifies the tarball. This wouldn't prevent someone from faking that chain of trust,
	but if the keyring is built into AlertWatch anyway, then the keys don't really expire to
	begin with. Without a proper CA, doing anything based on calendar dates is tricky.
	At some point it just becomes a bad re-implementation of TLS.
	
	We'll put this off until we have to think about expiring keys.

- If we don't have the version name inside the tarball, can an attacker manipulate version names
of packages to do something evil? What about accidentally?

# Conclusion

This is a good idea and I'll start on it next week once the last bugs in the automatic WiFi are
fixed.
