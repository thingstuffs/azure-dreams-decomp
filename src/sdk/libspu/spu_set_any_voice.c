/* One register pair of the sound chip with a bit for each voice: read, set, clear or replace.
 * This is Sony's library code. It is C, and not library data, because the disc has a state of the routine
 * between two releases that are at hand (docs/evidence/slus_library_code.md). */
#include "sdk/libspu_internal.h"

/* The first register that _spu_RQmask counts from: key off. */
#define FIRST_VOICE_BITS 0xC6

/* Returns the 24 voice bits of the registers low and high after the change. While register writes are held
 * back, the change goes to the copy in memory and the pair is marked for the later transfer. */
u32 _SpuSetAnyVoice(s32 voice_operation, u32 voices, s32 low, s32 high) {
    u32 register_voice_mask;

    if (_spu_env & 1) {
        register_voice_mask = ((_spu_RQ[high] & 0xFF) << 16) | _spu_RQ[low];
    } else {
        register_voice_mask = ((_spu_RXX[high] & 0xFF) << 16) | _spu_RXX[low];
    }

    switch (voice_operation) {
    case SPU_ON:
        if (_spu_env & 1) {
            _spu_RQ[low] |= voices;
            _spu_RQ[high] |= (voices >> 16) & 0xFF;
            _spu_RQmask |= 1 << ((low - FIRST_VOICE_BITS) >> 1);
        } else {
            _spu_RXX[low] |= voices;
            _spu_RXX[high] |= (voices >> 16) & 0xFF;
        }
        register_voice_mask |= voices & 0xFFFFFF;
        break;
    case SPU_OFF:
        if (_spu_env & 1) {
            _spu_RQ[low] &= ~voices;
            _spu_RQ[high] &= ~((voices >> 16) & 0xFF);
            _spu_RQmask |= 1 << ((low - FIRST_VOICE_BITS) >> 1);
        } else {
            _spu_RXX[low] &= ~voices;
            _spu_RXX[high] &= ~((voices >> 16) & 0xFF);
        }
        register_voice_mask &= ~(voices & 0xFFFFFF);
        break;
    case SPU_BIT:
        if (_spu_env & 1) {
            _spu_RQ[low] = voices;
            _spu_RQ[high] = (voices >> 16) & 0xFF;
            _spu_RQmask |= 1 << ((low - FIRST_VOICE_BITS) >> 1);
        } else {
            _spu_RXX[low] = voices;
            _spu_RXX[high] = (voices >> 16) & 0xFF;
        }
        register_voice_mask = voices & 0xFFFFFF;
        break;
    }
    return register_voice_mask & 0xFFFFFF;
}
