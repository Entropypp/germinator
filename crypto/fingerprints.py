"""Use the native libwally module for BIP39/BIP32 fingerprint derivation."""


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
    if len(words) not in (12, 24):
        raise ValueError("Expected 12 or 24 BIP39 words")
    if not all(isinstance(word, str) and word for word in words):
        raise ValueError("Mnemonic words must be non-empty strings")

    from crypto.bip39_checksum import final_word_candidates

    return words[-1].lower() in final_word_candidates(words[:-1])


def fingerprint_from_seed(seed):
    if not isinstance(seed, (bytes, bytearray)) or not 16 <= len(seed) <= 64:
        raise ValueError("BIP32 seed must be 16-64 bytes")

    from germinator_crypto import fingerprint_from_seed as native_fingerprint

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

    from germinator_crypto import master_fingerprint as native_fingerprint

    return native_fingerprint(mnemonic, passphrase)
