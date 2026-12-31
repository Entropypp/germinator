#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "py/runtime.h"
#include "wally_bip32.h"
#include "wally_bip39.h"
#include "wally_core.h"
#include "wally_crypto.h"

static bool wally_initialized;

static void secure_clear(void *buffer, size_t length)
{
    volatile uint8_t *p = buffer;

    while (length-- > 0) {
        *p++ = 0;
    }
}

static const char *get_string_arg(mp_obj_t obj, size_t *length)
{
    if (!mp_obj_is_str(obj)) {
        mp_raise_TypeError(MP_ERROR_TEXT("expected a string"));
    }

    const char *value = mp_obj_str_get_data(obj, length);
    if (memchr(value, '\0', *length) != NULL) {
        mp_raise_ValueError(MP_ERROR_TEXT("embedded NUL is not supported"));
    }

    return value;
}

static void ensure_wally_initialized(void)
{
    if (!wally_initialized) {
        mp_printf(&mp_plat_print, "[seedmate_crypto] wally_init started\n");
        if (wally_init(0) != WALLY_OK) {
            mp_raise_msg(
                &mp_type_RuntimeError,
                MP_ERROR_TEXT("libwally initialization failed"));
        }
        wally_initialized = true;
        mp_printf(&mp_plat_print, "[seedmate_crypto] wally_init finished\n");
    }
}

static void secure_free_string(char *value, size_t length)
{
    if (value) {
        secure_clear(value, length);
        m_del(char, value, length);
    }
}

void seedmate_pbkdf2_progress(uint32_t completed, uint32_t total)
{
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] PBKDF2 progress: %u/%u rounds\n",
        (unsigned)completed,
        (unsigned)total);
}

static mp_obj_t seedmate_probe(void)
{
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] probe entered: per-round PBKDF2 debug build\n");
    const char *build_marker = "native-ready-pbkdf2-round-debug";
    mp_obj_t result = mp_obj_new_str(build_marker, strlen(build_marker));
    mp_printf(&mp_plat_print, "[seedmate_crypto] probe finished\n");
    return result;
}
static MP_DEFINE_CONST_FUN_OBJ_0(seedmate_probe_obj, seedmate_probe);

static mp_obj_t seedmate_sha256(mp_obj_t input_obj)
{
    size_t input_length;
    const char *input = get_string_arg(input_obj, &input_length);
    unsigned char digest[SHA256_LEN] = {0};
    char hex_digest[SHA256_LEN * 2];
    static const char hex[] = "0123456789abcdef";

    mp_printf(&mp_plat_print, "[seedmate_crypto] SHA-256 started\n");
    int ret = wally_sha256(
        (const unsigned char *)input, input_length, digest, sizeof(digest));
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] SHA-256 finished: status=%d\n",
        ret);
    if (ret != WALLY_OK) {
        secure_clear(digest, sizeof(digest));
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("SHA-256 failed"));
    }

    for (size_t i = 0; i < sizeof(digest); ++i) {
        hex_digest[i * 2] = hex[digest[i] >> 4];
        hex_digest[i * 2 + 1] = hex[digest[i] & 0x0f];
    }
    secure_clear(digest, sizeof(digest));

    mp_obj_t result = mp_obj_new_str(hex_digest, sizeof(hex_digest));
    secure_clear(hex_digest, sizeof(hex_digest));
    return result;
}
static MP_DEFINE_CONST_FUN_OBJ_1(seedmate_sha256_obj, seedmate_sha256);

static int seed_to_fingerprint(
    const unsigned char *seed, size_t seed_length, char output[8])
{
    struct ext_key master_key = {0};
    unsigned char fingerprint[BIP32_KEY_FINGERPRINT_LEN] = {0};
    static const char hex[] = "0123456789ABCDEF";

    mp_printf(&mp_plat_print, "[seedmate_crypto] BIP32 derivation started\n");
    int ret = bip32_key_from_seed(
        seed, seed_length, BIP32_VER_MAIN_PRIVATE, 0, &master_key);
    if (ret == WALLY_OK) {
        ret = bip32_key_get_fingerprint(
            &master_key, fingerprint, sizeof(fingerprint));
    }
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] BIP32 derivation finished: status=%d\n",
        ret);
    if (ret == WALLY_OK) {
        for (size_t i = 0; i < sizeof(fingerprint); ++i) {
            output[i * 2] = hex[fingerprint[i] >> 4];
            output[i * 2 + 1] = hex[fingerprint[i] & 0x0f];
        }
    }

    secure_clear(fingerprint, sizeof(fingerprint));
    secure_clear(&master_key, sizeof(master_key));
    return ret;
}

static mp_obj_t seedmate_master_fingerprint(
    mp_obj_t mnemonic_obj, mp_obj_t passphrase_obj)
{
    mp_printf(&mp_plat_print, "[seedmate_crypto] master_fingerprint entered\n");
    size_t mnemonic_length;
    size_t passphrase_length;
    mp_printf(&mp_plat_print, "[seedmate_crypto] reading string arguments\n");
    const char *mnemonic_data =
        get_string_arg(mnemonic_obj, &mnemonic_length);
    const char *passphrase_data =
        get_string_arg(passphrase_obj, &passphrase_length);
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] string arguments read: mnemonic=%u bytes, passphrase=%u bytes\n",
        (unsigned)mnemonic_length,
        (unsigned)passphrase_length);
    unsigned char seed[BIP39_SEED_LEN_512] = {0};
    char fingerprint[8];
    size_t written = 0;

    if (passphrase_length > SIZE_MAX - 2 ||
        mnemonic_length > SIZE_MAX - passphrase_length - 2) {
        mp_raise_ValueError(MP_ERROR_TEXT("BIP39 input is too long"));
    }

    ensure_wally_initialized();

    mp_printf(&mp_plat_print, "[seedmate_crypto] allocating native input buffers\n");
    const size_t inputs_length = mnemonic_length + passphrase_length + 2;
    char *inputs = m_new(char, inputs_length);
    char *mnemonic = inputs;
    char *passphrase = inputs + mnemonic_length + 1;
    memcpy(mnemonic, mnemonic_data, mnemonic_length);
    mnemonic[mnemonic_length] = '\0';
    memcpy(passphrase, passphrase_data, passphrase_length);
    passphrase[passphrase_length] = '\0';

    size_t mnemonic_words = mnemonic_length ? 1 : 0;
    for (size_t i = 0; i < mnemonic_length; ++i) {
        mnemonic_words += mnemonic[i] == ' ';
    }
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] native fingerprint input: words=%u, mnemonic bytes=%u, passphrase bytes=%u\n",
        (unsigned)mnemonic_words,
        (unsigned)mnemonic_length,
        (unsigned)passphrase_length);
    mp_printf(&mp_plat_print, "[seedmate_crypto] BIP39 seed derivation started\n");
    int ret = bip39_mnemonic_to_seed(
        mnemonic, passphrase, seed, sizeof(seed), &written);
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] BIP39 seed derivation finished: status=%d\n",
        ret);
    if (ret != WALLY_OK || written != sizeof(seed)) {
        secure_clear(seed, sizeof(seed));
        secure_free_string(inputs, inputs_length);
        mp_raise_ValueError(MP_ERROR_TEXT("BIP39 seed derivation failed"));
    }

    ret = seed_to_fingerprint(seed, written, fingerprint);
    secure_clear(seed, sizeof(seed));
    secure_free_string(inputs, inputs_length);
    if (ret != WALLY_OK) {
        secure_clear(fingerprint, sizeof(fingerprint));
        mp_raise_ValueError(MP_ERROR_TEXT("BIP32 fingerprint derivation failed"));
    }

    mp_obj_t result = mp_obj_new_str(fingerprint, sizeof(fingerprint));
    secure_clear(fingerprint, sizeof(fingerprint));
    return result;
}
static MP_DEFINE_CONST_FUN_OBJ_2(
    seedmate_master_fingerprint_obj, seedmate_master_fingerprint);

static mp_obj_t seedmate_mnemonic_validate(mp_obj_t mnemonic_obj)
{
    size_t mnemonic_length;
    const char *mnemonic_data =
        get_string_arg(mnemonic_obj, &mnemonic_length);

    ensure_wally_initialized();
    if (mnemonic_length == SIZE_MAX) {
        mp_raise_ValueError(MP_ERROR_TEXT("BIP39 input is too long"));
    }
    char *mnemonic = m_new(char, mnemonic_length + 1);
    memcpy(mnemonic, mnemonic_data, mnemonic_length);
    mnemonic[mnemonic_length] = '\0';
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] native validation entered: mnemonic bytes=%u\n",
        (unsigned)mnemonic_length);
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] standalone mnemonic validation started\n");
    int ret = bip39_mnemonic_validate(NULL, mnemonic);
    secure_free_string(mnemonic, mnemonic_length + 1);
    mp_printf(
        &mp_plat_print,
        "[seedmate_crypto] standalone mnemonic validation finished: status=%d\n",
        ret);
    return mp_obj_new_bool(ret == WALLY_OK);
}
static MP_DEFINE_CONST_FUN_OBJ_1(
    seedmate_mnemonic_validate_obj, seedmate_mnemonic_validate);

static mp_obj_t seedmate_fingerprint_from_seed(mp_obj_t seed_obj)
{
    mp_buffer_info_t seed;
    char fingerprint[8];

    mp_get_buffer_raise(seed_obj, &seed, MP_BUFFER_READ);
    if (seed.len < 16 || seed.len > 64) {
        mp_raise_ValueError(MP_ERROR_TEXT("seed must be 16 to 64 bytes"));
    }

    ensure_wally_initialized();
    if (seed_to_fingerprint(seed.buf, seed.len, fingerprint) != WALLY_OK) {
        secure_clear(fingerprint, sizeof(fingerprint));
        mp_raise_ValueError(MP_ERROR_TEXT("BIP32 fingerprint derivation failed"));
    }

    mp_obj_t result = mp_obj_new_str(fingerprint, sizeof(fingerprint));
    secure_clear(fingerprint, sizeof(fingerprint));
    return result;
}
static MP_DEFINE_CONST_FUN_OBJ_1(
    seedmate_fingerprint_from_seed_obj, seedmate_fingerprint_from_seed);

static const mp_rom_map_elem_t seedmate_crypto_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_seedmate_crypto)},
    {MP_ROM_QSTR(MP_QSTR_probe), MP_ROM_PTR(&seedmate_probe_obj)},
    {MP_ROM_QSTR(MP_QSTR_sha256), MP_ROM_PTR(&seedmate_sha256_obj)},
    {MP_ROM_QSTR(MP_QSTR_master_fingerprint),
        MP_ROM_PTR(&seedmate_master_fingerprint_obj)},
    {MP_ROM_QSTR(MP_QSTR_mnemonic_validate),
        MP_ROM_PTR(&seedmate_mnemonic_validate_obj)},
    {MP_ROM_QSTR(MP_QSTR_fingerprint_from_seed),
        MP_ROM_PTR(&seedmate_fingerprint_from_seed_obj)},
};
static MP_DEFINE_CONST_DICT(
    seedmate_crypto_globals, seedmate_crypto_globals_table);

const mp_obj_module_t seedmate_crypto_module = {
    .base = {&mp_type_module},
    .globals = (mp_obj_dict_t *)&seedmate_crypto_globals,
};

MP_REGISTER_MODULE(MP_QSTR_seedmate_crypto, seedmate_crypto_module);
