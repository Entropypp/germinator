# Native crypto module

The UI, screens, and Waveshare LCD driver remain Python. `germinator_crypto` is
compiled into a custom MicroPython RP2 firmware and uses libwally for BIP39
PBKDF2-SHA512 and BIP32 master fingerprint derivation.

The Python `crypto.fingerprints.master_fingerprint(words, passphrase)` wrapper
preserves the show-seed UI API. The native module also exposes
`germinator_crypto.master_fingerprint(mnemonic, passphrase)`,
`germinator_crypto.mnemonic_validate(mnemonic)`, and
`germinator_crypto.fingerprint_from_seed(seed)` for direct callers.

```python
from crypto.fingerprints import master_fingerprint
fingerprint = master_fingerprint(words, passphrase="")
```

Inputs must be NFKD-normalized UTF-8. The show-seed wrapper currently accepts
ASCII only, matching the imported Python implementation. Intermediate seed and
private-key buffers are cleared in C after fingerprint calculation. This module
does not generate entropy or create mnemonics.

## Building custom MicroPython firmware

Initialize the libwally submodule and its CMake patch, then build MicroPython
for the Pico 2 with this repository's `modules/micropython.cmake` as
`USER_C_MODULES`. The GitHub Actions workflow does this against a pinned
MicroPython revision and publishes `firmware.uf2`.

libwally allocates with C `malloc()`, so `modules/micropython.cmake` reserves
at least 16 KB of C heap (the RP2 port's default is none).

The Python application files are not frozen into that firmware; install or
copy them to the board separately as with the current MicroPython setup.
The host libwally tests and cross-build verify compilation, not execution on
the LCD hardware. Do not use this as a production wallet until entropy
generation, secret lifetime, and the complete hardware behavior have been
reviewed.
