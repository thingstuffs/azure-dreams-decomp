/* SPU voice attribute writes, attribute reads and selected voice key-state queries. */
#include "slus/jtbl_8005F134.h"
#include "common.h"
#include "engine/audio/spu.h"
#include "engine/audio.h"


/* Applies masked pitch, volume, sample-address and envelope settings to the selected SPU voices. */
void apply_spu_voice_attributes(SpuVoiceAttr_ *attr)
{
    s32 voice;
    u32 mask;
    s32 reg_base;
    s32 set_all;
    s32 left_volume;
    s32 right_volume;
    s32 volume_mode;
    s32 env_mode;
    u16 env_value;
    u16 adsr;
    u16 raw_volume;
    u16 sample_note;
    u16 note;
    s16 volume_setting;
    volatile s32 delay_step;
    volatile s32 delay_value;

    mask = attr->mask;
    set_all = (mask == 0);
    for (voice = 0; voice < 24; voice++) {
        if (attr->voice & (1 << voice)) {
            reg_base = voice * 8;
            if (set_all || (mask & SPU_VOICE_PITCH)) {
                spu_registers[voice * 8 + 2] = attr->pitch;
            }
            if (set_all || (mask & SPU_VOICE_SAMPLE_NOTE)) {
                spu_voice_sample_notes[voice] = attr->sample_note;
            }
            if (set_all || (mask & SPU_VOICE_NOTE)) {
                sample_note = spu_voice_sample_notes[voice];
                note = attr->note;
                spu_registers[reg_base + 2] =
                    _spu_note2pitch(sample_note >> 8, sample_note & 0xFF, note >> 8, note & 0xFF);
            }
            if (set_all || (mask & SPU_VOICE_VOLL)) {
                volume_mode = 0;
                raw_volume = attr->volume.left;
                left_volume = raw_volume & 0x7FFF;
                if (set_all || (mask & SPU_VOICE_VOLMODEL)) {
                    volume_setting = attr->volmode.left;
                    switch (volume_setting) {
                    case SPU_VOICE_LINEARIncN:
                        volume_mode = 0x8000;
                        break;
                    case SPU_VOICE_LINEARIncR:
                        volume_mode = 0x9000;
                        break;
                    case SPU_VOICE_LINEARDecN:
                        volume_mode = 0xA000;
                        break;
                    case SPU_VOICE_LINEARDecR:
                        volume_mode = 0xB000;
                        break;
                    case SPU_VOICE_EXPIncN:
                        volume_mode = 0xC000;
                        break;
                    case SPU_VOICE_EXPIncR:
                        volume_mode = 0xD000;
                        break;
                    case SPU_VOICE_EXPDec:
                        volume_mode = 0xE000;
                        break;
                    default:
                        break;
                    }
                }
                if (volume_mode != 0) {
                    if (attr->volume.left >= 0x80) {
                        left_volume = 0x7F;
                    } else if (attr->volume.left < 0) {
                        left_volume = 0;
                    }
                }
                spu_registers[reg_base + 0] = left_volume | volume_mode;
            }
            if (set_all || (mask & SPU_VOICE_VOLR)) {
                volume_mode = 0;
                raw_volume = attr->volume.right;
                right_volume = raw_volume & 0x7FFF;
                if (set_all || (mask & SPU_VOICE_VOLMODER)) {
                    volume_setting = attr->volmode.right;
                    switch (volume_setting) {
                    case SPU_VOICE_LINEARIncN:
                        volume_mode = 0x8000;
                        break;
                    case SPU_VOICE_LINEARIncR:
                        volume_mode = 0x9000;
                        break;
                    case SPU_VOICE_LINEARDecN:
                        volume_mode = 0xA000;
                        break;
                    case SPU_VOICE_LINEARDecR:
                        volume_mode = 0xB000;
                        break;
                    case SPU_VOICE_EXPIncN:
                        volume_mode = 0xC000;
                        break;
                    case SPU_VOICE_EXPIncR:
                        volume_mode = 0xD000;
                        break;
                    case SPU_VOICE_EXPDec:
                        volume_mode = 0xE000;
                        break;
                    default:
                        break;
                    }
                }
                if (volume_mode != 0) {
                    if (attr->volume.right >= 0x80) {
                        right_volume = 0x7F;
                    } else if (attr->volume.right < 0) {
                        right_volume = 0;
                    }
                }
                spu_registers[reg_base + 1] = right_volume | volume_mode;
            }
            if (set_all || (mask & SPU_VOICE_WDSA)) {
                _spu_FsetRXXa(reg_base + 3, attr->addr);
            }
            if (set_all || (mask & SPU_VOICE_LSAX)) {
                _spu_FsetRXXa(reg_base + 7, attr->loop_addr);
            }
            if (set_all || (mask & SPU_VOICE_ADSR_ADSR1)) {
                spu_registers[reg_base + 4] = attr->adsr1;
            }
            if (set_all || (mask & SPU_VOICE_ADSR_ADSR2)) {
                spu_registers[reg_base + 5] = attr->adsr2;
            }
            if (set_all || (mask & SPU_VOICE_ADSR_AR)) {
                env_value = attr->ar;
                if (env_value >= 0x80) {
                    env_value = 0x7F;
                }
                env_mode = 0;
                if (set_all || (mask & SPU_VOICE_ADSR_AMODE)) {
                    if (attr->a_mode == SPU_VOICE_EXPIncN) {
                        env_mode = 0x80;
                    }
                }
                adsr = spu_registers[reg_base + 4];
                adsr = (adsr & 0xFF) | ((env_value | env_mode) << 8);
                spu_registers[reg_base + 4] = adsr;
            }
            if (set_all || (mask & SPU_VOICE_ADSR_DR)) {
                env_value = attr->dr;
                if (env_value >= 0x10) {
                    env_value = 0xF;
                }
                adsr = spu_registers[reg_base + 4];
                adsr = (adsr & 0xFF0F) | (env_value << 4);
                spu_registers[reg_base + 4] = adsr;
            }
            if (set_all || (mask & SPU_VOICE_ADSR_SR)) {
                env_value = attr->sr;
                if (env_value >= 0x80) {
                    env_value = 0x7F;
                }
                env_mode = 0x100;
                if (set_all || (mask & SPU_VOICE_ADSR_SMODE)) {
                    switch (attr->s_mode) {
                    case SPU_VOICE_LINEARIncN:
                        env_mode = 0;
                        break;
                    case SPU_VOICE_EXPIncN:
                        env_mode = 0x200;
                        break;
                    case SPU_VOICE_EXPDec:
                        env_mode = 0x300;
                        break;
                    }
                }
                adsr = spu_registers[reg_base + 5];
                adsr = (adsr & 0x3F) | ((env_value | env_mode) << 6);
                spu_registers[reg_base + 5] = adsr;
            }
            if (set_all || (mask & SPU_VOICE_ADSR_RR)) {
                env_value = attr->rr;
                if (env_value >= 0x20) {
                    env_value = 0x1F;
                }
                env_mode = 0;
                if (set_all || (mask & SPU_VOICE_ADSR_RMODE)) {
                    switch (attr->r_mode) {
                    case SPU_VOICE_LINEARDecN:
                        env_mode = 0;
                        break;
                    case SPU_VOICE_EXPDec:
                        env_mode = 0x20;
                        break;
                    }
                }
                adsr = spu_registers[reg_base + 5];
                adsr = (adsr & 0xFFC0) | (env_value | env_mode);
                spu_registers[reg_base + 5] = adsr;
            }
            if (set_all || (mask & SPU_VOICE_ADSR_SL)) {
                env_value = attr->sl;
                if (env_value >= 0x10) {
                    env_value = 0xF;
                }
                adsr = spu_registers[reg_base + 4];
                adsr = (adsr & 0xFFF0) | env_value;
                spu_registers[reg_base + 4] = adsr;
            }
        }
    }
    delay_value = 1;
    for (delay_step = 0; delay_step < 2; delay_step++) {
        delay_value = delay_value * 13;
    }
}

