#include "common.h"

#include "engine/script.h"
#include "slus.h"
#include "slus/data.h"

#include "engine/message/state.h"
#include "engine/message.h"


/* Opcode 0x1D: Play a voice / CD audio cue (two 32-bit words) and send SD_Call(AUDIO_PLAY_CD_CUE); waits while sound is busy. */
void script_play_voice_cue(MessageWindow *window)
{
    s32 runtime_state;
    s32 owner_gate;
    u8 *command_ptr;
    u8 *second_word_ptr;
    u32 command_word;
    u32 payload_word;
    u32 table_index;

    runtime_state = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
    owner_gate = check_state_or_global_flags(window);
    if (owner_gate != 0) {
        if (runtime_state != SOUND_STATUS_IDLE) {
            window->message_handler = 0;
            window->cursor--;
            return;
        }
    } else if (runtime_state == SOUND_STATUS_STARTING || runtime_state == SOUND_STATUS_FADING_OUT) {
        window->message_handler = 0;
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
                  dispatch_entry_resource_values[script_command_resource_indices[table_index]],
                  command_word,
                  payload_word);
    SD_Call(AUDIO_PLAY_CD_CUE);
    window->message_handler = 0;
}
