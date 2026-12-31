# Native crypto module

The UI, screens, and Waveshare LCD driver remain Python. `germinator_crypto` is
compiled into a custom MicroPython RP2 firmware and uses libwally for BIP39
PBKDF2-SHA512 and BIP32 master fingerprint derivation.

The Python `crypto.fingerprints.master_fingerprint(words, passphrase)` wrapper
is used by the restore UI. The native module also exposes
`germinator_crypto.master_fingerprint(mnemonic, passphrase)`,
`germinator_crypto.mnemonic_validate(mnemonic)`, and
`germinator_crypto.fingerprint_from_seed(seed)` for direct callers.

```python
from crypto.fingerprints import master_fingerprint
fingerprint = master_fingerprint(words, passphrase="")
```

Inputs must be NFKD-normalized UTF-8. The Python wrapper currently accepts
ASCII only, matching the imported Python implementation. Intermediate seed and
private-key buffers are cleared in C after fingerprint calculation; this does
not erase all Python or library copies of sensitive data. This module does not
generate entropy or create mnemonics. The restore UI checks the mnemonic in
Python before calling the native fingerprint function.

## Building custom MicroPython firmware

On a Linux host with Git, CMake, Make, an ARM embedded GCC toolchain and
newlib installed, run the following from the Germinator repository root:

```sh
git submodule update --init --recursive
bash scripts/apply-libwally-patches.sh

git clone https://github.com/micropython/micropython.git ../micropython
git -C ../micropython checkout 8901e00870844386bdd15d3f724379e282b470d1
make -C ../micropython/ports/rp2 BOARD=RPI_PICO2 submodules
make -C ../micropython/mpy-cross -j2
make -C ../micropython/ports/rp2 BOARD=RPI_PICO2 \
  USER_C_MODULES="$PWD/modules/micropython.cmake" -j2
```

The UF2 is `../micropython/ports/rp2/build-RPI_PICO2/firmware.uf2`.
The checkout path `../micropython` must not already exist for the clone; use a
separate checkout if necessary. The libwally patch script modifies the submodule
working tree and is safe to rerun when its patch is already applied.

The [CI workflow](../.github/workflows/ci.yml) pins the same MicroPython
revision, builds host libwally tests and uploads the UF2 as
`germinator-pico2-micropython-libwally` when the firmware job succeeds.
If a run shows `action_required`, it must be approved before an artifact exists.

libwally allocates with C `malloc()`, so `modules/micropython.cmake` reserves
at least 16 KB of C heap (the RP2 port's default is none).

The Python application files are not frozen into the firmware; copy them
separately as described in the [installation instructions](../README.md#install).
Use matching application and firmware revisions.

### Checks and troubleshooting

Run the application tests from the repository root with
`python3 -m unittest discover -s tests`. Host libwally tests and cross-builds
do not establish correctness or safety on the physical device.

To check fingerprint derivation in Thonny, use **only this public test
mnemonic**, never a real seed:

```python
import germinator_crypto
mnemonic = "abandon " * 11 + "about"
print(germinator_crypto.master_fingerprint(mnemonic, ""))
```

The expected result is `73C5DA0A`. The native call is synchronous; wait for it
to finish before interrupting it. If the import fails, check that the custom
UF2 and matching app version are installed, rather than stock MicroPython.

If fingerprint derivation hangs without output on a custom build, check that
`modules/micropython.cmake` is included and reserves the C heap. Earlier builds
with no C heap panicked on libwally's first `malloc`, potentially before console
output was delivered. A clean firmware rebuild may be needed after renaming a
native module. Avoid printing real mnemonics, passphrases or derived secrets
in diagnostics.

Do not use this as a production wallet until entropy generation, secret
lifetime, and complete hardware behavior have been independently reviewed and
tested.
