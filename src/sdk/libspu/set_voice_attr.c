/* The attributes of voices, from the record of the caller to the registers of the sound chip.
 * This is Sony's library code. It is C, and not library data, because the disc has a state of the routine
 * between two releases that are at hand (docs/evidence/slus_library_code.md). */
#include "sdk/libspu_internal.h"

/* The eight registers of one voice. */
enum { VOLUME_LEFT, VOLUME_RIGHT, PITCH, START_ADDRESS, ADSR1, ADSR2, ENVELOPE, LOOP_ADDRESS };

#define LOAD_ADSR_FIELD(dst, source, bits) \
{ \
    (dst) = (source); \
    if ((dst) >= (1 << (bits))) { \
        (dst) = (1 << (bits)) - 1; \
    } \
}

#define CLAMP_SWEEP_VOLUME(level, sweep, sample) \
{ \
    if ((sweep) != 0) { \
        if ((sample) >= 0x80) { \
            (level) = 0x7F; \
        } else if ((sample) < 0) { \
            (level) = 0; \
        } \
    } \
}

/* Sets the attributes that mask names, all of them for a mask of zero, in every voice whose bit is set. */
void SpuSetVoiceAttr(SpuVoiceAttr *attr)
{
    s32 voice;
    u32 mask;
    s32 base;
    s32 all;
    s32 volume;
    s32 mode;
    s32 rate_mode;
    u16 field;
    u16 value;
    volatile s32 step;
    volatile s32 wait;

    mask = attr->mask;
    all = mask == 0;
    for (voice = 0; voice < 24; voice++) {
        if (attr->voice & (1 << voice)) {
            base = voice * 8;
            if (all || (mask & SPU_VOICE_PITCH)) {
                _spu_RXX[base + PITCH] = attr->pitch;
            }
            if (all || (mask & SPU_VOICE_SAMPLE_NOTE)) {
                _spu_voice_centerNote[voice] = attr->sample_note;
            }
            if (all || (mask & SPU_VOICE_NOTE)) {
                _spu_RXX[base + PITCH] =
                    _spu_note2pitch(_spu_voice_centerNote[voice] >> 8, _spu_voice_centerNote[voice] & 0xFF,
                                    attr->note >> 8, attr->note & 0xFF);
            }
            if (all || (mask & SPU_VOICE_VOLL)) {
                mode = 0;
                volume = attr->volume.left & 0x7FFF;
                if (all || (mask & SPU_VOICE_VOLMODEL)) {
                    switch (attr->volmode.left) {
                    case SPU_VOICE_LINEARIncN:
                        mode = 0x8000;
                        break;
                    case SPU_VOICE_LINEARIncR:
                        mode = 0x9000;
                        break;
                    case SPU_VOICE_LINEARDecN:
                        mode = 0xA000;
                        break;
                    case SPU_VOICE_LINEARDecR:
                        mode = 0xB000;
                        break;
                    case SPU_VOICE_EXPIncN:
                        mode = 0xC000;
                        break;
                    case SPU_VOICE_EXPIncR:
                        mode = 0xD000;
                        break;
                    case SPU_VOICE_EXPDec:
                        mode = 0xE000;
                        break;
                    }
                }
                CLAMP_SWEEP_VOLUME(volume, mode, attr->volume.left);
                _spu_RXX[base + VOLUME_LEFT] = volume | mode;
            }
            if (all || (mask & SPU_VOICE_VOLR)) {
                mode = 0;
                volume = attr->volume.right & 0x7FFF;
                if (all || (mask & SPU_VOICE_VOLMODER)) {
                    switch (attr->volmode.right) {
                    case SPU_VOICE_LINEARIncN:
                        mode = 0x8000;
                        break;
                    case SPU_VOICE_LINEARIncR:
                        mode = 0x9000;
                        break;
                    case SPU_VOICE_LINEARDecN:
                        mode = 0xA000;
                        break;
                    case SPU_VOICE_LINEARDecR:
                        mode = 0xB000;
                        break;
                    case SPU_VOICE_EXPIncN:
                        mode = 0xC000;
                        break;
                    case SPU_VOICE_EXPIncR:
                        mode = 0xD000;
                        break;
                    case SPU_VOICE_EXPDec:
                        mode = 0xE000;
                        break;
                    }
                }
                CLAMP_SWEEP_VOLUME(volume, mode, attr->volume.right);
                _spu_RXX[base + VOLUME_RIGHT] = volume | mode;
            }
            if (all || (mask & SPU_VOICE_WDSA)) {
                _spu_FsetRXXa(base + START_ADDRESS, attr->addr);
            }
            if (all || (mask & SPU_VOICE_LSAX)) {
                _spu_FsetRXXa(base + LOOP_ADDRESS, attr->loop_addr);
            }
            if (all || (mask & SPU_VOICE_ADSR_ADSR1)) {
                _spu_RXX[base + ADSR1] = attr->adsr1;
            }
            if (all || (mask & SPU_VOICE_ADSR_ADSR2)) {
                _spu_RXX[base + ADSR2] = attr->adsr2;
            }
            if (all || (mask & SPU_VOICE_ADSR_AR)) {
                LOAD_ADSR_FIELD(field, attr->ar, 7);
                rate_mode = 0;
                if (all || (mask & SPU_VOICE_ADSR_AMODE)) {
                    if (attr->a_mode == SPU_VOICE_EXPIncN) {
                        rate_mode = 0x80;
                    }
                }
                value = _spu_RXX[base + ADSR1];
                value &= 0xFF;
                value |= ((field | rate_mode) << 8);
                _spu_RXX[base + ADSR1] = value;
            }
            if (all || (mask & SPU_VOICE_ADSR_DR)) {
                LOAD_ADSR_FIELD(field, attr->dr, 4);
                value = _spu_RXX[base + ADSR1];
                value &= 0xFF0F;
                value |= (field << 4);
                _spu_RXX[base + ADSR1] = value;
            }
            if (all || (mask & SPU_VOICE_ADSR_SR)) {
                LOAD_ADSR_FIELD(field, attr->sr, 7);
                rate_mode = 0x100;
                if (all || (mask & SPU_VOICE_ADSR_SMODE)) {
                    switch (attr->s_mode) {
                    case SPU_VOICE_LINEARIncN:
                        rate_mode = 0;
                        break;
                    case SPU_VOICE_EXPIncN:
                        rate_mode = 0x200;
                        break;
                    case SPU_VOICE_EXPDec:
                        rate_mode = 0x300;
                        break;
                    }
                }
                value = _spu_RXX[base + ADSR2];
                value &= 0x3F;
                value |= ((field | rate_mode) << 6);
                _spu_RXX[base + ADSR2] = value;
            }
            if (all || (mask & SPU_VOICE_ADSR_RR)) {
                LOAD_ADSR_FIELD(field, attr->rr, 5);
                rate_mode = 0;
                if (all || (mask & SPU_VOICE_ADSR_RMODE)) {
                    if (attr->r_mode == SPU_VOICE_LINEARDecN) {
                        rate_mode = 0;
                    } else if (attr->r_mode == SPU_VOICE_EXPDec) {
                        rate_mode = 0x20;
                    }
                }
                value = _spu_RXX[base + ADSR2];
                value &= 0xFFC0;
                value |= (field | rate_mode);
                _spu_RXX[base + ADSR2] = value;
            }
            if (all || (mask & SPU_VOICE_ADSR_SL)) {
                LOAD_ADSR_FIELD(field, attr->sl, 4);
                value = _spu_RXX[base + ADSR1];
                value &= 0xFFF0;
                value |= field;
                _spu_RXX[base + ADSR1] = value;
            }
        }
    }

    /* The registers need a moment before the next access. */
    wait = 1;
    for (step = 0; step < 2; step++) {
        wait *= 13;
    }
}
