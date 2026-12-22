#include "slus/jtbl_80057A94.h"
#include "slus.h"
#include "common.h"
#include "sdk/libsnd.h"
#include "engine/audio/spu.h"



/*
 * Changes a selected tone's fields and envelope bits, or configures SPU reverb from a channel command.
 */
void apply_tone_parameter_command(AudioChannelControl *command) {
    VagAtr *cell;
    SpuReverbAttr attributes;
    u32 operation;

    cell = audio_get_current_bank_tone_record(command, command->tone_parameter & 0xF);
    operation = command->tone_operation;
    switch (operation) {
    case 1:
        cell->mode = command->tone_value;
        break;
    case 2:
        cell->min = command->tone_value;
        break;
    case 3:
        cell->max = command->tone_value;
        break;
    case 4:
        cell->adsr1 = (cell->adsr1 & 0xFF) | ((0x7F - command->tone_value) << 8);
        break;
    case 5:
        cell->adsr1 = (cell->adsr1 & 0xFF) | ((0x7F - command->tone_value) << 8) | 0x8000;
        break;
    case 6:
        cell->adsr1 = (cell->adsr1 & 0xFF0F) | ((command->tone_value << 1) & 0xF0);
        break;
    case 7:
        cell->adsr1 = (cell->adsr1 & 0xFFF0) | (command->tone_value >> 3);
        break;
    case 8:
        cell->adsr2 = (cell->adsr2 & 0x603F) | ((0x7F - command->tone_value) << 6);
        break;
    case 9:
        cell->adsr2 = (cell->adsr2 & 0x603F) | ((0x7F - command->tone_value) << 6) | 0x8000;
        break;
    case 10:
        cell->adsr2 = (cell->adsr2 & 0xFFC0) | ((0x7F - command->tone_value) >> 3);
        break;
    case 11:
        cell->adsr2 = ((cell->adsr2 & 0xFFC0) | ((0x7F - command->tone_value) >> 3)) | 0x20;
        break;
    case 12:
        if (command->tone_value < 0x41) {
            cell->adsr2 |= 0x4000;
        } else {
            cell->adsr2 &= 0xBFFF;
        }
        break;
    case 15:
        if (is_tone_parameter_flag_set() == 1) {
            SpuSetReverb(0);
        }
        if (command->tone_value != 0) {
            attributes.mask = 1;
            attributes.mode = command->tone_value;
            sound_ram_reserve_mode[0] = command->tone_value;
            SpuSetReverbModeParam(&attributes);
            SpuSetReverb(1);
        }
        break;
    case 16:
        attributes.mask = 6;
        attributes.depth.left = command->tone_value << 8;
        attributes.depth.right = command->tone_value << 8;
        SpuSetReverbModeParam(&attributes);
        SpuSetReverb(1);
        break;
    case 17:
        attributes.mask = 0x10;
        attributes.feedback = command->tone_value;
        SpuSetReverbModeParam(&attributes);
        break;
    case 18:
    case 19:
        attributes.mask = 8;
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
