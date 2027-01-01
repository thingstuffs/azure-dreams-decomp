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
        command_type = command & AUDIO_GROUP_MASK;
        if (command_code == AUDIO_QUEUE_EMPTY) {
            break;
        }
        switch (command_type) {
        case AUDIO_GROUP_EVENT:
            dispatch_audio_event(command_code);
            break;
        case AUDIO_PLAY_CD_CUE:
            audio_dispatch_stream_request(command_code);
            break;
        case AUDIO_PLAY_SEQUENCE:
            dispatch_sequence_command(command_code);
            break;
        case AUDIO_GROUP_COMMON_EFFECT:
        case AUDIO_GROUP_SPECIAL_EFFECT:
        case AUDIO_GROUP_SEQUENCE_EFFECT:
        case AUDIO_GROUP_SCENE_EFFECT:
            start_or_stop_effect_voices(command & 0xFFFF);
            break;
        }
    }
    service_audio_channels();
    clear_audio_command_queue();
}
