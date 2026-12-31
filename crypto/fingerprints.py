"""Use the native libwally module for BIP39/BIP32 fingerprint derivation."""

import time


def _ticks_ms():
    ticks_ms = getattr(time, "ticks_ms", None)
    if ticks_ms is not None:
        return ticks_ms()
    return int(time.time() * 1000)


def _ticks_diff(end, start):
    ticks_diff = getattr(time, "ticks_diff", None)
    if ticks_diff is not None:
        return ticks_diff(end, start)
    return end - start


def _mnemonic_text(words):
    if len(words) not in (12, 24):
        raise ValueError("Expected 12 or 24 BIP39 words")
    if not all(isinstance(word, str) and word for word in words):
        raise ValueError("Mnemonic words must be non-empty strings")

    mnemonic = " ".join(word.lower() for word in words)
    try:
        mnemonic.encode("ascii")
    except UnicodeError:
        raise ValueError(
            "Only ASCII supported; Unicode requires BIP39 NFKD normalization"
        )
    return mnemonic


def validate_mnemonic(words):
    """Validate the BIP39 checksum using the bounded final-word candidates."""
    print("[RESTORE DEBUG] Python checksum validation started")
    if len(words) not in (12, 24):
        raise ValueError("Expected 12 or 24 BIP39 words")
    if not all(isinstance(word, str) and word for word in words):
        raise ValueError("Mnemonic words must be non-empty strings")

    from crypto.bip39_checksum import final_word_candidates

    started = _ticks_ms()
    valid = words[-1].lower() in final_word_candidates(words[:-1])
    elapsed = _ticks_diff(_ticks_ms(), started)
    print(
        "[RESTORE DEBUG] Python checksum validation finished: "
        "%d ms, valid=%s" % (elapsed, valid)
    )
    return valid


def fingerprint_from_seed(seed):
    if not isinstance(seed, (bytes, bytearray)) or not 16 <= len(seed) <= 64:
        raise ValueError("BIP32 seed must be 16-64 bytes")

    from seedmate_crypto import fingerprint_from_seed as native_fingerprint

    return native_fingerprint(seed)


def master_fingerprint(words, passphrase=""):
    """Return the BIP32 master fingerprint for an English BIP39 mnemonic."""
    if not isinstance(passphrase, str):
        raise ValueError("Passphrase must be a string")
    mnemonic = _mnemonic_text(words)
    try:
        passphrase.encode("ascii")
    except UnicodeError:
        raise ValueError(
            "Only ASCII supported; Unicode requires BIP39 NFKD normalization"
        )

    print("[RESTORE DEBUG] importing seedmate_crypto")
    from seedmate_crypto import master_fingerprint as native_fingerprint
    print("[RESTORE DEBUG] seedmate_crypto import finished")

    print("[RESTORE DEBUG] native fingerprint call started")
    started = _ticks_ms()
    fingerprint = native_fingerprint(mnemonic, passphrase)
    elapsed = _ticks_diff(_ticks_ms(), started)
    print(
        "[RESTORE DEBUG] native fingerprint call finished: %d ms" % elapsed
    )
    return fingerprint
