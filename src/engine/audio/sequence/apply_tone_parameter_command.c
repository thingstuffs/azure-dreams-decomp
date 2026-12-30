#include "engine/audio/tone_and_reverb.h"
#include "slus.h"
#include "common.h"
#include "sdk/libsnd.h"
#include "engine/audio/spu.h"

enum { VAB_DECAY_MASK = 0xF0 };



/* AudioChannelControl.tone_value controls envelope rates and sustain direction. */
enum ToneControlRange {
    TONE_SUSTAIN_RISE_MIN = 0x41, /* Select rising sustain at this value and above by clearing the direction bit */
    TONE_RATE_INPUT_MAX = 0x7F, /* Invert the seven-bit rate before packing the requested envelope field */
};

/* The low nibble of AudioChannelControl.nrpn_high selects a tone within a program. */
enum VabToneSelector {
    VAB_TONE_INDEX_MASK = 0xF, /* Keep the tone index used to look up the record for a parameter change */
};

/*
 * Changes a selected tone's fields and envelope bits, or configures SPU reverb from a channel command.
 */
void apply_tone_parameter_command(AudioChannelControl *command) {
    VagAtr *tone;
    SpuReverbAttr attributes;

    tone = audio_get_current_bank_tone_record(command, command->nrpn_high & VAB_TONE_INDEX_MASK);
    switch (command->tone_operation) {
    case TONE_SET_MODE:
        tone->mode = command->tone_value;
        break;
    case TONE_SET_LOWEST_NOTE:
        tone->min = command->tone_value;
        break;
    case TONE_SET_HIGHEST_NOTE:
        tone->max = command->tone_value;
        break;
    case TONE_SET_ATTACK_LINEAR:
        tone->adsr1 = (tone->adsr1 & 0xFF) | ((TONE_RATE_INPUT_MAX - command->tone_value) << 8);
        break;
    case TONE_SET_ATTACK_EXPONENTIAL:
        tone->adsr1 = (tone->adsr1 & 0xFF) | ((TONE_RATE_INPUT_MAX - command->tone_value) << 8) |
            VAB_EXP_ATTACK_WRITE_BIT;
        break;
    case TONE_SET_DECAY:
        tone->adsr1 = (tone->adsr1 & 0xFF0F) | ((command->tone_value << 1) & VAB_DECAY_MASK);
        break;
    case TONE_SET_SUSTAIN_LEVEL:
        tone->adsr1 = (tone->adsr1 & 0xFFF0) | (command->tone_value >> 3);
        break;
    case TONE_SET_SUSTAIN_LINEAR:
        tone->adsr2 = (tone->adsr2 & 0x603F) | ((TONE_RATE_INPUT_MAX - command->tone_value) << 6);
        break;
    case TONE_SET_SUSTAIN_EXPONENTIAL:
        tone->adsr2 = (tone->adsr2 & 0x603F) | ((TONE_RATE_INPUT_MAX - command->tone_value) << 6) | 0x8000;
        break;
    case TONE_SET_RELEASE_LINEAR:
        tone->adsr2 = (tone->adsr2 & 0xFFC0) | ((TONE_RATE_INPUT_MAX - command->tone_value) >> 3);
        break;
    case TONE_SET_RELEASE_EXPONENTIAL:
        tone->adsr2 = ((tone->adsr2 & 0xFFC0) | ((TONE_RATE_INPUT_MAX - command->tone_value) >> 3)) | 0x20;
        break;
    case TONE_SET_SUSTAIN_DIRECTION:
        if (command->tone_value < TONE_SUSTAIN_RISE_MIN) {
            tone->adsr2 |= 0x4000;
        } else {
            tone->adsr2 &= 0xBFFF;
        }
        break;
    case TONE_SET_REVERB_TYPE:
        if (SpuGetReverb() == SPU_ON) {
            SpuSetReverb(SPU_OFF);
        }
        if (command->tone_value != SPU_REV_MODE_OFF) {
            attributes.mask = SPU_REV_MODE;
            attributes.mode = command->tone_value;
            sound_ram_reserve_mode[0] = command->tone_value;
            SpuSetReverbModeParam(&attributes);
            SpuSetReverb(SPU_ON);
        }
        break;
    case TONE_SET_REVERB_DEPTH:
        attributes.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
        attributes.depth.left = command->tone_value << 8;
        attributes.depth.right = command->tone_value << 8;
        SpuSetReverbModeParam(&attributes);
        SpuSetReverb(SPU_ON);
        break;
    case TONE_SET_ECHO_FEEDBACK:
        attributes.mask = SPU_REV_FEEDBACK;
        attributes.feedback = command->tone_value;
        SpuSetReverbModeParam(&attributes);
        break;
    case TONE_SET_ECHO_DELAY:
    case TONE_SET_DELAY_DELAY:
        attributes.mask = SPU_REV_DELAYTIME;
        attributes.delay = command->tone_value;
        SpuSetReverbModeParam(&attributes);
        break;
    case 0:
    case 13:
    case 14:
    case 20:
    case 21:
    case 22:
    default:
        break;
    }
}
