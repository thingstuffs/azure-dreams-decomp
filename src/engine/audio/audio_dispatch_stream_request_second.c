#include "shared/audio_commands.h"
#include "common.h"
#include "slus.h"
#include "engine/audio.h"
#include "engine/audio/data.h"




/* Dispatch commands by type until a zero code, then finalize processing. */
void drain_audio_commands_and_service_channels(void) {
    s32 command_code;
    s32 command;
    s32 command_type;

    audio_queue_drain_count[0] += 1;
    while (1) {
        command = pop_audio_queue();
        command_code = command & 0xFFFF;
        command_type = command & 0xF00;
        if (command_code == 0) {
            break;
        }
        switch (command_type) {
        case 0x0:
            dispatch_audio_event(command_code);
            break;
        case AUDIO_PLAY_CD_CUE:
            audio_dispatch_stream_request(command_code);
            break;
        case AUDIO_PLAY_SEQUENCE:
            dispatch_audio_command(command_code);
            break;
        case 0x500:
        case 0x700:
        case 0x800:
        case 0x600:
            start_or_stop_effect_voices(command & 0xFFFF);
            break;
        }
    }
    service_audio_channels();
    clear_audio_command_queue();
}
