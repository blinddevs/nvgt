# argon2 (vendored)

Argon2id password hashing, from the reference implementation by Daniel Dinu, Dmitry Khovratovich,
Jean-Philippe Aumasson and Samuel Neves (the PHC winner), release 20190702, which is the version
the Argon2 specification (RFC 9106) was written against.

- Upstream: https://github.com/P-H-C/phc-winner-argon2, tag 20190702
- Licence: CC0 1.0 or Apache 2.0, at your option (see LICENSE). No copyleft, nothing to negotiate.

## What is here

`include/argon2.h` is the public header. `src/` holds the library itself:

- `argon2.c` - the entry points (`argon2id_hash_encoded`, `argon2id_verify`, ...)
- `core.c`, `core.h` - the algorithm
- `ref.c` - the portable block-filling function
- `encoding.c`, `encoding.h` - the `$argon2id$v=19$m=...,t=...,p=...$salt$hash` text encoding
- `thread.c`, `thread.h` - lane threads, used only when parallelism is above 1
- `blake2/` - the BLAKE2b hash Argon2 is built on

Upstream's `opt.c` (SSE2/AVX2/AVX-512 block filling), the command line program (`run.c`), the
benchmark, the test driver and the known-answer generator are not here. `ref.c` is used on every
platform instead of `opt.c` because `opt.c` needs per-architecture intrinsics and CPU dispatch that
would have to be right for MSVC, GCC and Clang on x86-64 and ARM alike, and a portable implementation
that is definitely correct is worth more than a faster one that might not build somewhere. If the
speed ever matters, `opt.c` is the thing to add, chosen at build time for x86-64 only.

Nothing in the vendored files has been modified. `src/password.cpp` in the engine is the only code
that calls into them.

## Updating

Download the newer tag, replace `include/` and the files listed above, and check that
`argon2_encodedlen`, `argon2id_hash_encoded` and `argon2id_verify` still have the same signatures.
A new release that changes the encoding version (`v=19`) would need `src/password.cpp` to accept it,
and every hash written before that would still need to verify.
