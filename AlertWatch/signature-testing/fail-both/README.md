These signatures should all fail on both updaters.

Signatures 8 through 11 will require generating a test secret key
via script

1. An empty file
2. A random byte
3. A null byte
4. 32 random bytes
5. 63 random bytes
6. 64 random bytes
7. 65 random bytes
8. The first 63 bytes of a valid old signature
9. A valid old signature with one byte prepended to the beginning
10. A valid old signature for the wrong file
11. A valid old signature from the wrong key
