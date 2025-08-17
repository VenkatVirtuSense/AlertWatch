# Explanation of keyring.json

As of commit 169c9409cd3f, AlertWatch supports a new cryptographic signature
format that lets us put multiple signatures onto a release and automatically
update if any of our trusted public keys have signed that release.

keyring.json is a JSON array containing all the trusted public keys.

To keep the JSON format simple, the keyring has no fields for nicknames or
comments, so I'll be writing them down here.

When we want to rotate a key out, we should replace it with the new public key 
in the keyring. We can't rotate all the keys at once, or the old versions that
are in production won't be able to trust the new signatures. In the future
we can push keyring updates through the config server, so they won't
require an update or reboot.

There isn't any particular order to the keyring. AlertWatch will always search
for signatures from all the keys it knows about. If any key has an invalid
signature, it will cancel the update, even if other signatures are valid and
the update would normally be verified.
However, it will ignore unknown keys with the assumption that they are new keys.

In the future we might want to revoke old keys after they're rotated, so 
that new updaters won't be vulnerable to a downgrade attack signed by old
(possibly compromised) keys. In that case the keyring JSON format may change.
Because the keyring is shipped with the code right now, changing it is easy:
There is no case yet where a new AlertWatch must read an old keyring or an 
old AlertWatch must read a new keyring. In the future this might change.
Alternately, we could keep the revocation list in a different file. 

If we revoke the keys used to sign an older release, but then we want to install
it anyway, we can verify the release's checksums and sign it with the new keys.
The signature is detached from the release tarball, so signing a release doesn't
change its contents or its hash in any way.

Remember, secret keys must never leave the computer that generated them.
Public keys can be shared freely. The signatures you make will 
contain the public key automatically in case you need to check what it is.
There is no reason to open or copy the secret key file during normal signing.

## Updater keyring as of 2021-10Oct-04

| Generated     | Owner    | Storage device           | Public key                                                       |
| ------------- | -------- | ------------------------ | ---------------------------------------------------------------- |
| 2019 07Jul    | Trisha   | Persee 54:14:FD:01:48:B6 | 49f64e5df61617a54ca28a58f19dd8f14d266e8a1237e2f26c50cf7a74591fd4 |
| 2019 08Aug 05 | Mengyuan | VST15 dev Persee         | e0b727dd7f681d24d7b9adfcab825c79ef889dc377e3405f17e504ed7c308f23 |
| 2020 09Sep    | Shashank | ???                      | e79f7917487292288ba45428edaf4ac8f6726452755dcdc03ab27de1d252d057 |
| 2020 10Oct 20 | Trisha   | CD32 dev NUC             | 006b5a9204de5117ddea730825fd0a49dd37ed64160de5f4a8e28eddb6bdae81 |
| 2021 10Oct 04 | Mengyuan | CD61 dev NUC             | f09a06b149ea58dd4e4d402fb80bbaf0b920a991f79b22ffb0dd611c5b8c88da |
| 2021 12Dec 13 | Saket    | NUC 1C:69:7A:A7:A8:8C    | 122df2fb36593fe7f750ca3236800374fb9720a8b75e21b6fcbb23d05a946365 |
| 2023 05may 12 | Hithesh  | Laptop f8:5e:a0:2f:b5:7a | a31e1f32c15e036b2bc7ec663526f59cce021c0f2ba54edd1fbd560510ad7927 |
| 2023 05May 18 | Shashank | NUC 1c:69:7A:A7:E9:AC | f21ea0ebe31d8b628a38a0adaeb391fdc327862ac267be76110e74fc3c51c143 |

## Config keyring as of 2019-11Nov-01

(config signing never went to production, as of 2021 10Oct 04)

`0812f4d2d3b4c4327d41ef290b9e4d93c0e8767454e2efcdaa448569727cf6ee`

Trisha's key from VST4. (dev laptop) Generated around 2019 10Oct.

`d13832c04c99fb033eec5862f3be3b3e9a0b258cd9dc26e66c90ec5e651bf204`

Mengyuan's key from VST12. Generated on 2019 11Nov 1st.

