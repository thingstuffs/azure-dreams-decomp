#include "slus/jtbl_80057D20.h"
#include "common.h"
#include "slus.h"



/*
 * Applies channel controls to sequence state, refreshing voice pitch, volume, sustain or tone
 * parameters.
 *
 * Rodata owner: the row's switch emits its jump table(s) into this object's .rodata, placed at the
 * retail address by config/slus_modules.json (assets/800.bin carve).
 */
void audio_apply_channel_control(u8 channel, u8 control, u32 value)
{
    s32 stop_mask;
    s32 needs_refresh;
    AudioChannelControl *settings = &audio_channel_controls[channel];
    s32 refresh_notes = 0;
    s32 stopped_voices = 0;
    s32 voice_idx;
    u32 control_value;
    s32 entry_idx;
    s32 voice_status;
    s32 pending_voices;
    control_value = value;
    switch (control) {
    case 1:
        if (((u32) settings->vibrato_mode) < 0x40) {
            settings->vibrato_rate = control_value & 0xFF;
            settings->vibrato_limit = ((u8) control_value) << 1;
            if ((settings->vibrato_divisor != 0) && (settings->vibrato_limit != 0)) {
                settings->vibrato_step = ((u32) settings->vibrato_limit << 2) / settings->vibrato_divisor;
            }
            else {
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    if (audio_voice_records[voice_idx].channel == channel) {
                        audio_update_voice_pitch(&audio_voice_records[voice_idx], 1);
                    }
                }
            }
            if (((control_value & 0xFF) == 0) || (settings->vibrato_step == 0)) {
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    if (audio_voice_records[voice_idx].channel == channel) {
                        audio_update_voice_pitch(&audio_voice_records[voice_idx], 1);
                    }
                }
            }
        }
        else {
            settings->vibrato_rate = control_value & 0xFF;
            settings->vibrato_divisor = control_value & 0xFF;
            if (((control_value & 0xFF) != 0) && (settings->vibrato_limit != 0)) {
                settings->vibrato_step = (settings->vibrato_limit / (control_value & 0xFF)) << 1;
            }
            else {
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    if (audio_voice_records[voice_idx].channel == channel) {
                        audio_update_voice_pitch(&audio_voice_records[voice_idx], 1);
                    }
                }
            }
            if (((control_value & 0xFF) == 0) || (settings->vibrato_step == 0)) {
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    if (audio_voice_records[voice_idx].channel == channel) {
                        audio_update_voice_pitch(&audio_voice_records[voice_idx], 1);
                    }
                }
            }
        }
        noop_channel_control_notification(4, channel, settings->vibrato_rate);
        break;

    case 2:
        if (((u32) settings->vibrato_mode) < 0x40) {
            settings->vibrato_divisor = (u8) control_value;
        }
        else {
            settings->vibrato_limit = (control_value & 0xFF) << 1;
        }
        break;

    case 3:
        settings->vibrato_mode = control_value & 0xFF;
        break;

    case 4:
        settings->f28 = control_value & 0xFF;
        break;

    case 5:
        settings->portamento_time = control_value & 0xFF;
        break;

    case 7:
        {
            settings->unk_0C = control_value & 0xFF;
            pending_voices = 1;
            refresh_notes = pending_voices;
            noop_channel_control_notification(3, channel, control_value & 0xFF);
            break;
        }

    case 10:
        {
            settings->unk_04 = ((control_value & 0xFF) == 0) ? (1) : (control_value & 0xFF);
            pending_voices = 1;
            refresh_notes = pending_voices;
            noop_channel_control_notification(2, channel, settings->unk_04);
            break;
        }

    case 11:
        {
            settings->unk_14 = control_value & 0xFF;
            pending_voices = 1;
            refresh_notes = pending_voices;
            noop_channel_control_notification(5, channel, control_value & 0xFF);
            break;
        }

    case 12:
        {
            settings->unk_2C = control_value & 0xFF;
            pending_voices = 1;
            refresh_notes = pending_voices;
            break;
        }

    case 20:
        settings->f6C = control_value << 1;
        break;

    case 21:
        settings->f6E = control_value;
        break;

    case 22:
        settings->f68 = (control_value & 0xFF) << 4;
        settings->f64 = (control_value & 0xFF) << 4;
        settings->f6D = 0;
        settings->f5D = 1;
        break;

    case 23:
        settings->f6D = control_value;
        if (((control_value & 0xFF) != 0) && (settings->f68 != 0)) {
            settings->f70 = settings->f68 / (control_value & 0xFF);
            if (settings->f70 == 0) {
                settings->f70 = 1;
            }
        }
        break;

    case 25:
        settings->f88 = control_value << 1;
        break;

    case 26:
        settings->f8A = control_value;
        break;

    case 27:
        settings->f84 = (control_value & 0xFF) << 7;
        settings->f80 = (control_value & 0xFF) << 7;
        settings->f89 = 0;
        settings->f78 = 1;
        break;

    case 28:
        settings->f89 = control_value;
        if (((control_value & 0xFF) != 0) && (settings->f84 != 0)) {
            settings->f8C = settings->f84 / (control_value & 0xFF);
            if (settings->f8C == 0) {
                settings->f8C = 1;
            }
        }
        break;

    case 30:
        audio_master_level = control_value & 0xFF;
        audio_refresh_sequence_voice_volumes();
        break;

    case 64:
        for (entry_idx = 0; entry_idx < audio_voice_count; entry_idx++) {
            if (channel == audio_voice_records[entry_idx].channel) {
                if (((u32) (control_value & 0xFF)) < 0x40) {
                    for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                        if (((audio_voice_records[voice_idx].channel == channel) && (audio_voice_records[voice_idx].sustain_hold != 0))
                            && (audio_voice_records[voice_idx].velocity_flags & 0x80)) {
                            voice_status = audio_voice_masks[voice_idx];
                            pending_voices = stopped_voices;
                            pending_voices |= voice_status;
                            stopped_voices = pending_voices;
                            do {
                                SpuSetKey(0, audio_voice_masks[voice_idx]);
                                voice_status = SpuGetKeyStatus(audio_voice_masks[voice_idx]);
                            }
                            while ((voice_status != 2) && (voice_status != 0));
                            audio_voice_records[voice_idx].sustain_hold = 0;
                            audio_voice_records[voice_idx].active = 0;
                        }
                    }

                    audio_voice_records[entry_idx].sustain_hold = 0;
                }
                else {
                    audio_voice_records[entry_idx].sustain_hold = 1;
                }
            }
        }

        if (((u32) (control_value & 0xFF)) < 0x40) {
            audio_channel_controls[channel].f18 = 0;
        }
        else {
            audio_channel_controls[channel].f18 = 1;
        }
        break;

    case 91:
        settings->f30 = control_value & 0x7F;
        break;

    case 6:
        settings->tone_value = control_value;
        if ((settings->tone_parameter != 0x14) && (settings->tone_parameter != 0x1E)) {
            apply_tone_parameter_command(settings);
        }
        break;

    case 98:
        settings->tone_operation = control_value;
        break;

    case 99:
        settings->tone_parameter = control_value;
        break;

    case 120:

    case 121:

    case 123:
        audio_reset_sequence_tracks_and_channels();
        break;

    case 126:
        settings->f98 = control_value;
        break;

    default:
        break;
    }

    stop_mask = stopped_voices;
    if (stop_mask) {
        SpuSetKey(0, stop_mask);
    }
    needs_refresh = refresh_notes;
    if (needs_refresh) {
        for (entry_idx = 0; entry_idx < audio_voice_count; entry_idx++) {
            if ((channel == audio_voice_records[entry_idx].channel) && (audio_voice_records[entry_idx].active != 0)) {
                /* The channel table is still declared through its older view here (include/slus/jtbl_80057D20.h). */
                audio_compute_voice_stereo_volumes(&audio_voice_records[entry_idx], &audio_channel_controls[channel]);
                sound_set_indexed_voice_volumes(entry_idx, audio_voice_records[entry_idx].left_volume, audio_voice_records[entry_idx].right_volume);
            }
        }
    }
}
