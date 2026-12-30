#include "common.h"

#include "engine/script.h"
#include "slus.h"
#include "slus/data.h"

#include "engine/message/state.h"
#include "engine/message.h"

/* Opcode 0x1D: Play a voice cue from two words once the stream is idle; while skipping with Circle or Cross, wait
 * only for starting or fading out. */
void script_play_voice_cue(MessageWindow *window) {
    s32 stream_status;
    s32 not_skipping;
    u8 *command_ptr;
    u8 *second_word_ptr;
    u32 command_word;
    u32 payload_word;
    u32 table_index;

    stream_status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
    not_skipping = is_message_skip_inactive(window);
    if (not_skipping != 0) {
        if (stream_status != SOUND_STATUS_IDLE) {
            window->message_handler = NULL;
            window->cursor--;
            return;
        }
    } else if (stream_status == SOUND_STATUS_STARTING || stream_status == SOUND_STATUS_FADING_OUT) {
        window->message_handler = NULL;
        window->cursor--;
        return;
    }

    command_ptr = window->cursor;
    command_word = command_ptr[0] + (command_ptr[1] << 8) +
                   (command_ptr[2] << 16) + (command_ptr[3] << 24);
    second_word_ptr = command_ptr + 4;
    window->cursor = second_word_ptr;
    payload_word = command_ptr[4] + (second_word_ptr[1] << 8) +
                   (second_word_ptr[2] << 16) + (second_word_ptr[3] << 24);
    window->cursor = command_ptr + 8;
    table_index = (command_word >> 19) & 0x1F;
    command_word &= 0xFF07FFFF;

    sound_set_cd_cue_parameters(window->controller->cd_cue_param,
                                media_start_sectors[script_command_resource_indices[table_index]],
                                command_word,
                                payload_word);
    SD_Call(AUDIO_PLAY_CD_CUE);
    window->message_handler = NULL;
}
