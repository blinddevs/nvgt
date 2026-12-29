# Known weaknesses in the engine's crypto

This file records weaknesses that are known, understood, and deliberately not fixed yet, with the
reason each one is still there. Each entry says what the weakness is, what it costs, and what fixing
it would take.

## The AES initialisation vector is derived from the key, not random

`string_aes_encrypt()` in `src/crypto.cpp` hashes the key and then builds the 16-byte initialisation
vector from that hash (`iv[i] = key_hash[i * 2] ^ (4 * i + 1)`), so the same plaintext under the same
key always encrypts to the same ciphertext.

**What it costs.** Anyone holding two encrypted files can tell whether they contain the same plaintext
without the key, by comparing them. Encryption is supposed to hide exactly that. Where the plaintext
is guessable, a comparison against a known file also confirms a guess. And a ciphertext can be copied
over another file with the same content and will decrypt cleanly there.

**Why it is not fixed yet.** A random IV has to be stored alongside the ciphertext, which changes the
shape of every encrypted asset and save file the engine reads and writes. That is a file-format change
with a migration path, not a one-line edit, and it has to be made deliberately rather than in passing.

**What a fix looks like.** A fresh random 16-byte IV per encryption, written in front of the
ciphertext, with a length or version check on read so files in the old shape still load.
`string_aes_encrypt_r()` and the asset encryption path need the same treatment, since they go through
the same function.

**How this was found.** While promoting the quick tests into `test/case/crypt.nvgt`, the promoted test
asserted that two encryptions of the same text differ, which is what a random IV would give. It failed,
and the assertion was replaced with the guarantee that does hold: a second ciphertext still decrypts
back to the original. This note is where the weakness it exposed is recorded, so that removing the
assertion did not remove the knowledge.
