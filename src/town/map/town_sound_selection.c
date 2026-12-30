/* Sound selection. */
#include "slus/map_state.h"
#include "town/map/town_sound_selection.h"
#include "town/map.h"
#include "town/shop.h"
#include "engine/audio.h"

/* Copy the selected table pair into output halfwords 2 and 3. */
void copy_selected_sound_pair(s16 *output) {
    s32 pair_index;
    u16 *pair_table;
    u16 *pair;

    pair_index = get_monster_hut_size_index();
    pair_table = fallback_sound_pairs;
    pair = pair_table + (pair_index * 2);
    output[TOWN_SOUND_STREAM] = pair[0];
    output[TOWN_SOUND_SEQUENCE] = pair[1];
}

/* Special sequence_command values select a source for the stream and sequence pair. */
enum TownSoundMusicSource {
    TOWN_SOUND_REUSE_SAVED = -4, /* Copy the previously saved stream and sequence into the new selection */
    TOWN_SOUND_USE_FALLBACK = -2, /* Select the stream and sequence pair for the current monster hut size */
};

/* Builds a four-value town entry result using table data or a fallback lookup. */
s16 *build_town_sound_selection(s32 unused, s32 map_index) {
    s32 entry_index;
    s16 sequence_command;
    s16 *output;
    MapSoundSetting *copy_entries;
    s16 *copy_dest;

    town_sound_selection_scratch[TOWN_SOUND_BANK] = TOWN_SOUND_UNSET;
    output = town_sound_selection_scratch;
    output[TOWN_SOUND_COMMAND] = TOWN_SOUND_UNSET;
    output[TOWN_SOUND_STREAM] = TOWN_SOUND_UNSET;
    output[TOWN_SOUND_SEQUENCE] = TOWN_SOUND_UNSET;

    if (map_runtime_state.scene_selector != SCENE_PLACE) {
        entry_index = map_index;
    } else {
        MapSoundSetting *entries;
        MapSoundSetting *entry;

        entry_index = find_sound_entry_or_terminator_index(map_index);
        entries = map_sound_settings;

        entry = &entries[entry_index];
        if (entry->map_index != 0) {
            town_sound_selection_scratch[TOWN_SOUND_BANK] = entry->sound_effect_bank;
            output[TOWN_SOUND_COMMAND] = entry->sound_command;
            sequence_command = entry->sequence_command;
            switch (sequence_command) {
            case TOWN_SOUND_REUSE_SAVED:
                output[TOWN_SOUND_STREAM] = town_saved_sound[TOWN_SOUND_STREAM];
                output[TOWN_SOUND_SEQUENCE] = town_saved_sound[TOWN_SOUND_SEQUENCE];
                break;
            case TOWN_SOUND_USE_FALLBACK:
                copy_selected_sound_pair(output);
                break;
            default:
            {
                MapSoundSetting *found_entry;

                copy_dest = town_sound_selection_scratch;
                copy_entries = map_sound_settings;
                found_entry = &copy_entries[entry_index];
                copy_dest[TOWN_SOUND_STREAM] = found_entry->stream_index;
                copy_dest[TOWN_SOUND_SEQUENCE] = found_entry->sequence_command;
            }
                break;
            }
            return town_sound_selection_scratch;
        }
    }
    copy_selected_sound_pair(output);
    return town_sound_selection_scratch;
}

/* Loads a four-value record and applies the pending override to its first value. */
void load_town_sound_selection(void) {
    s16 *selection;
    s16 *active;

    SD_Call(AUDIO_STOP_EFFECTS);
    drain_audio_commands_and_service_channels();
    SD_Call(AUDIO_STOP_CD);
    drain_audio_commands_and_service_channels();
    audio_load_sound_effect_bank(2);
    load_sound_set(SOUND_SET_TOWN);

    selection = build_town_sound_selection(map_runtime_state.scene_selector, map_runtime_state.map_index);
    town_sound_selection[TOWN_SOUND_BANK] = selection[TOWN_SOUND_BANK];
    active = town_sound_selection;
    active[TOWN_SOUND_COMMAND] = selection[TOWN_SOUND_COMMAND];
    active[TOWN_SOUND_STREAM] = selection[TOWN_SOUND_STREAM];
    active[TOWN_SOUND_SEQUENCE] = selection[TOWN_SOUND_SEQUENCE];

    if (town_pending_sound.sound_effect_bank == TOWN_SOUND_CLEAR) {
        town_pending_sound.sound_effect_bank = TOWN_SOUND_UNSET;
        town_sound_selection[TOWN_SOUND_BANK] = TOWN_SOUND_UNSET;
    }
    if (town_pending_sound.sound_effect_bank != TOWN_SOUND_UNSET) {
        town_sound_selection[TOWN_SOUND_BANK] = town_pending_sound.sound_effect_bank;
    }
    if (town_sound_selection[TOWN_SOUND_BANK] != TOWN_SOUND_UNSET) {
        audio_load_sound_effect_bank(town_sound_selection[TOWN_SOUND_BANK]);
    }
}

/* Apply pending selections, update playback, and save the active state. */
void apply_town_sound_selection(void)
{
    u16 saved_command;
    u16 saved_stream;
    u16 saved_sequence;
    TownPendingSound *pending;
    s16 *active;
    s16 *previous;
    s16 *snapshot;
    s32 stream_index_or_command;
    s16 unset;
    u16 saved_effect_bank;

    pending = &town_pending_sound;
    if (pending->sound_command == TOWN_SOUND_CLEAR) {
        pending->sound_command = TOWN_SOUND_UNSET;
        town_sound_command[0] = TOWN_SOUND_UNSET;
    }
    if (pending->stream_index == TOWN_SOUND_CLEAR) {
        pending->stream_index = TOWN_SOUND_UNSET;
        town_stream_index[0] = TOWN_SOUND_UNSET;
    }
    if (pending->sequence_command == TOWN_SOUND_CLEAR) {
        pending->sequence_command = TOWN_SOUND_UNSET;
        town_sequence_command[0] = TOWN_SOUND_UNSET;
    }
    unset = TOWN_SOUND_UNSET;
    if (pending->sound_command != unset)
        town_sound_command[0] = pending->sound_command;
    if (pending->stream_index != unset)
        town_stream_index[0] = pending->stream_index;
    if (pending->sequence_command != unset)
        town_sequence_command[0] = pending->sequence_command;

    active = town_sound_selection;
    stream_index_or_command = active[TOWN_SOUND_STREAM];
    if (stream_index_or_command != unset) {
        previous = town_saved_sound;
        if (previous[TOWN_SOUND_STREAM] != stream_index_or_command) {
            SD_Call(AUDIO_STOP_SEQUENCE);
            drain_audio_commands_and_service_channels();
            load_sound_stream_and_sound_set(active[TOWN_SOUND_STREAM], SOUND_SET_TOWN);
            if (active[TOWN_SOUND_SEQUENCE] != unset) {
                stream_index_or_command = (u16)active[TOWN_SOUND_SEQUENCE];
                SD_Call(stream_index_or_command);
            }
        } else if (active[TOWN_SOUND_SEQUENCE] != unset) {
            if (previous[TOWN_SOUND_SEQUENCE] != active[TOWN_SOUND_SEQUENCE]) {
                SD_Call(AUDIO_STOP_SEQUENCE);
                drain_audio_commands_and_service_channels();
                stream_index_or_command = (u16)active[TOWN_SOUND_SEQUENCE];
                SD_Call(stream_index_or_command);
            } else if (scene_music_hold == SCENE_MUSIC_FREE) {
                SD_Call(AUDIO_STOP_SEQUENCE);
                drain_audio_commands_and_service_channels();
                stream_index_or_command = (u16)active[TOWN_SOUND_SEQUENCE];
                SD_Call(stream_index_or_command);
            }
        } else {
            SD_Call(AUDIO_STOP_SEQUENCE);
            drain_audio_commands_and_service_channels();
        }
    } else {
        SD_Call(AUDIO_STOP_SEQUENCE);
        drain_audio_commands_and_service_channels();
        if (active[TOWN_SOUND_SEQUENCE] != stream_index_or_command) {
            stream_index_or_command = (u16)active[TOWN_SOUND_SEQUENCE];
            SD_Call(stream_index_or_command);
        }
    }

    active = town_sound_selection;
    unset = TOWN_SOUND_UNSET;
    if (active[TOWN_SOUND_COMMAND] != unset)
        SD_Call((u16)active[TOWN_SOUND_COMMAND]);
    town_pending_sound.sound_effect_bank = unset;
    town_pending_sound.sound_command = unset;
    town_pending_sound.stream_index = unset;
    town_pending_sound.sequence_command = unset;
    saved_effect_bank = town_sound_selection[TOWN_SOUND_BANK];
    scene_music_hold = SCENE_MUSIC_FREE;
    town_saved_sound[TOWN_SOUND_BANK] = saved_effect_bank;
    saved_command = active[TOWN_SOUND_COMMAND];
    saved_stream = active[TOWN_SOUND_STREAM];
    saved_sequence = active[TOWN_SOUND_SEQUENCE];
    snapshot = town_saved_sound;
    snapshot[TOWN_SOUND_COMMAND] = saved_command;
    snapshot[TOWN_SOUND_STREAM] = saved_stream;
    snapshot[TOWN_SOUND_SEQUENCE] = saved_sequence;
}
