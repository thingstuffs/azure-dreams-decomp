#include "common.h"
#include "slus/runtime_directory.h"
#include "engine/audio.h"
#include "slus.h"

/*
 * Sends the low 16 bits to SD_Call unless runtime_dispatch_mode_alias is 2; returns zero when
 * disabled.
 */
short enqueue_audio_command_unless_dungeon_mode(int sound_command) {
    if (runtime_dispatch_mode_alias[0] != SCENE_CATEGORY_DUNGEON) {
        return SD_Call((unsigned short)sound_command);
    }

    return 0;
}
