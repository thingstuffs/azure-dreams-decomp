/* Sound sequence replay. */
#include "slus/map_state.h"
#include "town/map/sound_sequence_replay_g00650.h"
#include "town/map.h"
#include "town/shop.h"
#include "engine/audio.h"

/* town_sd_sq_callagain_sub: replay and record the town or fallback sequence with the supplied flags. */
s32 town_sd_sq_callagain_sub(s32 sequence_flags) {
    s32 entry_index;
    s16 town_stream;
    s16 town_sequence;
    u16 fallback_stream;
    u16 fallback_sequence;
    MapSoundSetting *town_entry;
    MapSoundSetting *town_entries;
    u16 *fallback_entries;
    u16 *fallback_entry;
    s32 fallback_index;
        /* Both branches build the SD_Call argument in the same variable, sequence, to match the original. */
    s32 sequence;

    entry_index = find_sound_entry_or_terminator_index(map_runtime_state.map_index);
    if (map_runtime_state.scene_selector == SCENE_PLACE) {
        s16 *current_sound;

        current_sound = town_saved_sound;
        town_entries = map_sound_settings;
        town_entry = town_entries + entry_index;
        town_stream = town_entry->stream_index;
        current_sound[TOWN_SOUND_STREAM] = town_stream;
        if (town_stream != TOWN_SOUND_UNSET) {
            load_sound_stream_and_sound_set(town_entry->stream_index, SOUND_SET_TOWN);
        }
        town_sequence = town_entry->sequence_command;
        current_sound[TOWN_SOUND_SEQUENCE] = town_sequence;
        if (town_sequence == TOWN_SOUND_UNSET) {
            return 1;
        }
        sequence = town_entry->sequence_command;
        sequence |= sequence_flags;
        sequence = (u16)sequence;
    } else {
        fallback_index = get_monster_hut_size_index();
        fallback_entries = fallback_sound_pairs;
        fallback_entry = fallback_entries + (fallback_index * 2);
        fallback_stream = fallback_entry[0];
        town_saved_sound[TOWN_SOUND_STREAM] = fallback_stream;
        load_sound_stream_and_sound_set(fallback_stream, SOUND_SET_TOWN);
        fallback_sequence = fallback_entry[1];
        town_saved_sound[TOWN_SOUND_SEQUENCE] = fallback_sequence;
        sequence = fallback_sequence | sequence_flags;
        sequence = (u16)sequence;
                /* The argument is fully prepared before the shared call, to match the original. */
    }
    SD_Call(sequence);
    return 1;
}

/* town_sd_sq_callagain: replay the town sequence with flags 0x9000. */
s32 town_sd_sq_callagain(void) {
    return town_sd_sq_callagain_sub(AUDIO_OP_FADE_IN_FAST);
}
