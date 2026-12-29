#include "slus/map_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "town/map.h"
#include "town/map/sound_selection_g00648.h"

/* town_sd_se_callagain: Reset the CD stream positions and the CD mix and, in SCENE_PLACE, load the map's sound effect
 * bank and send its sound command again. Return 1. */
s32 town_sd_se_callagain(void) {
    MapRuntimeState *town_state;
    s32 entry_index;
    MapSoundSetting *entries;
    MapSoundSetting *entry;

    town_state = &map_runtime_state;
    entry_index = find_sound_entry_or_terminator_index(town_state->map_index);
    reset_cd_stream_positions_and_mix();
    if (town_state->scene_selector == SCENE_PLACE) {
        entries = map_sound_settings;
        entry = &entries[entry_index];
        if (entry->sound_effect_bank != TOWN_SOUND_UNSET) {
            audio_load_sound_effect_bank(entry->sound_effect_bank);
        }
        if ((s16)entry->sound_command != TOWN_SOUND_UNSET) {
            SD_Call(entry->sound_command);
        }
    }
    return 1;
}
