#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus/data.h"
#include "shared/audio_commands.h"

/*
 * Fires event 0x74 when the CD read position reaches its target or the pending read check fails.
 * The shared task record is passed to the pending-read check.
 * cd_stream_end_sector is declared as an array on purpose; without it the access does not match.
 */
void check_cd_stream_end(void) {
    if ((u32)sound_get_cd_sector_position() < cd_stream_end_sector[0]) {
        if (update_audio_fade(&sound_stream_task) == -1) {
            audio_handle_stream_control_event(AUDIO_STOP_CD);
        }
    } else {
        audio_handle_stream_control_event(AUDIO_STOP_CD);
    }
}
