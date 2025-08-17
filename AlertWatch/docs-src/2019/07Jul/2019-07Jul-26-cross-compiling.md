# Cross-compiling

I looked into cross-compiling.

It's hard. Always.

## C++

Compiling C++ for ARM, on ARM, is not too bad. We are doing this now, and it's
deterministic.

Compiling C++ for Intel, on Intel, is easier. I believe Shashank did this for his
dev VM. However, the binaries can't be deterministic (because they're not ARM)
and so without very detailed testing it's hard to guarantee that the runtime
behavior will be deterministic.

Compiling C++ for ARM, on Intel, is not fun. I don't know if I was ever able to 
do this at home. (I have a DragonBox OpenPandora games console which is ARM, and
is a huge pain to compile for) I think I did a "hello world" and then decided
it was easier to guarantee runtime determinism with testing, or to ignore it.

I tried doing it again with a Xubuntu VM and ran into a snarl where I had to install
the armhf versions of the libraries that the Orbbec is using. I got Ubuntu to
read from Orbbec's armhf apt repositories, but since the VM is x64, Ubuntu didn't
want to install it - It warned me that I'd have to install all my x64 libraries
first, which would break the system.

This may be down to a limitation of Ubuntu - I could try layering Nix or Guix
over the top of it and seeing how they do. This is something that I think
I've seen on their feature list.

## Rust

I'd like to convert parts of AlertWatch to Rust. The obvious candidates are
the cryptography functions called by the updater, and the updater itself.
Both are mostly decoupled from AlertWatch. They run in their own process(es)
already. They're keystones for our update security model, and it would be nice
to have them in a language that's easier to test, crashes less, and is memory-safe.

Rust does have ARM Linux as a high-priority target, so again I found that native 
compiling for Intel on Intel or for ARM on ARM was easy. Rust can definitely
compile and run on the Orbbec just fine.

Unfortunately, I thought the cross-compiling story would be easier. But some 
Rust libraries depend on C libraries, which means some Rust compiling is also
C compiling, and Rust can't fix it. In this case I wanted to use Rust's curl
wrapper. 

With some great difficulty I got something to compile. I think I told it to
compile OpenSSL and curl from scratch, and statically link them. This is a
huge waste of resources, but at least it's easy to do. However, the resulting
Rust program said the Orbbec's glibc was too old. The Intel host must have 
compiled for a newer glibc than what the Orbbec has installed.

## Clang and musl

At that point I thought maybe I could use musl, a statically-linked C library,
alternative to GNU's glibc. But I think GCC doesn't support musl or something.
So then I thought I could have Rust use Clang to link instead of GCC.
(Rust doesn't have its own linker, I guess) I couldn't figure that out and
at that point I felt like I had wasted too much time, and all I could do was
salvage it by writing up this document about how hard it was.

## Takeaway

1. I could try cross-compiling from Nix or Guix. C++ is probably easier.

2. I could still do native Rust compiling on the Orbbec. I'd have to ask
Mengyuan and Shashank to install Rustup and Cargo, which can take up a lot
of disk space. But in my opinion it's much easier to manage versions of Rust
and add testing code and things like that. 

## Update July 29th

I was able to cross-compile the GNU hello executable using Guix on my VM,
but since it was compiled for glibc 2.28 it doesn't work on the Orbbec
which has glibc 2.23
