// Link the working tree's ordinary C translation unit with this test adapter.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <LumenCore.h>
#include <LumeHistory.h>
#include <LumeSocial.h>
#include <LumeBlueprint.h>
#define PARITY_EXPORT
#include "Candidate.h"

PARITY_API const Candidate *candidate_api(void)
{
    static Candidate api;
    api = (Candidate){
        ll_size(), ll_state_size(), sizeof(LLHistory),
        ll_init_rules, ll_rules, ll_history_init, ll_history_step, ll_step, ll_valid,
        ll_hash, ll_tide_hash, ll_social_hash, ll_shore_hashes, ll_blueprint_hash, ll_taste_hash
    };
    return &api;
}

PARITY_API int sha256(const void *data, unsigned size, char hex[65])
{
    static const char digits[] = "0123456789abcdef";
    unsigned char bytes[32];
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, NULL, 0, (PUCHAR)data, size, bytes, sizeof bytes))
        return 0;
    for (int i = 0; i < 32; ++i) {
        hex[2 * i] = digits[bytes[i] >> 4];
        hex[2 * i + 1] = digits[bytes[i] & 15];
    }
    hex[64] = 0;
    return 1;
}
