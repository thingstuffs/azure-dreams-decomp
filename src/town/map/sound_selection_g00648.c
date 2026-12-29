/* Sound selection. */
#include "slus/map_state.h"
#include "town/map/sound_selection_g00648.h"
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
    output[2] = pair[0];
    output[3] = pair[1];
}

/* Builds a four-value town entry result using table data or a fallback lookup. */
s16 *build_town_sound_selection(s32 unused, s32 index) {
    s32 entry_index;
    s16 sequence_command;
    s16 *output;
    MapSoundSetting *copy_entries;
    s16 *copy_dest;

    town_sound_selection_scratch[0] = -1;
    output = town_sound_selection_scratch;
    output[1] = -1;
    output[2] = -1;
    output[3] = -1;

    if (map_runtime_state.scene_selector != SCENE_PLACE) {
        entry_index = index;
    } else {
        MapSoundSetting *entries;
        MapSoundSetting *entry;

        entry_index = find_sound_entry_or_terminator_index(index);
        entries = map_sound_settings;

        entry = &entries[entry_index];
        if (entry->map_index != 0) {
            town_sound_selection_scratch[0] = entry->sound_effect_bank;
            output[1] = entry->sound_command;
            sequence_command = entry->sequence_command;
            switch (sequence_command) {
            case -4:
                output[2] = town_saved_sound[2];
                output[3] = town_saved_sound[3];
                break;
            case -2:
                copy_selected_sound_pair(output);
                break;
            default:
            {
                MapSoundSetting *found_entry;

                copy_dest = town_sound_selection_scratch;
                copy_entries = map_sound_settings;
                found_entry = &copy_entries[entry_index];
                copy_dest[2] = found_entry->stream_index;
                copy_dest[3] = found_entry->sequence_command;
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
    load_sound_set(0);

    selection = build_town_sound_selection(map_runtime_state.scene_selector, map_runtime_state.map_index);
    town_sound_selection[0] = selection[0];
    active = town_sound_selection;
    active[1] = selection[1];
    active[2] = selection[2];
    active[3] = selection[3];

    if (town_pending_sound.sound_effect_bank == -5) {
        town_pending_sound.sound_effect_bank = -1;
        town_sound_selection[0] = -1;
    }
    if (town_pending_sound.sound_effect_bank != -1) {
        town_sound_selection[0] = town_pending_sound.sound_effect_bank;
    }
    if (town_sound_selection[0] != -1) {
        audio_load_sound_effect_bank(town_sound_selection[0]);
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
    s32 stream_or_command;
    s16 unset;
    u16 saved_effect_bank;

    pending = &town_pending_sound;
    if (pending->sound_command == -5) {
        pending->sound_command = -1;
        town_sound_command[0] = -1;
    }
    if (pending->stream_index == -5) {
        pending->stream_index = -1;
        town_stream_index[0] = -1;
    }
    if (pending->sequence_command == -5) {
        pending->sequence_command = -1;
        town_sequence_command[0] = -1;
    }
    unset = -1;
    if (pending->sound_command != unset)
        town_sound_command[0] = pending->sound_command;
    if (pending->stream_index != unset)
        town_stream_index[0] = pending->stream_index;
    if (pending->sequence_command != unset)
        town_sequence_command[0] = pending->sequence_command;

    active = town_sound_selection;
    stream_or_command = active[2];
    if (stream_or_command != unset) {
        previous = town_saved_sound;
        if (previous[2] != stream_or_command) {
            SD_Call(AUDIO_STOP_SEQUENCE);
            drain_audio_commands_and_service_channels();
            load_sound_stream_and_sound_set(active[2], 0);
            if (active[3] != unset) {
                stream_or_command = (u16)active[3];
                SD_Call(stream_or_command);
            }
        } else if (active[3] != unset) {
            if (previous[3] != active[3]) {
                SD_Call(AUDIO_STOP_SEQUENCE);
                drain_audio_commands_and_service_channels();
                stream_or_command = (u16)active[3];
                SD_Call(stream_or_command);
            } else if (scene_music_hold == 0) {
                SD_Call(AUDIO_STOP_SEQUENCE);
                drain_audio_commands_and_service_channels();
                stream_or_command = (u16)active[3];
                SD_Call(stream_or_command);
            }
        } else {
            SD_Call(AUDIO_STOP_SEQUENCE);
            drain_audio_commands_and_service_channels();
        }
    } else {
        SD_Call(AUDIO_STOP_SEQUENCE);
        drain_audio_commands_and_service_channels();
        if (active[3] != stream_or_command) {
            stream_or_command = (u16)active[3];
            SD_Call(stream_or_command);
        }
    }

    active = town_sound_selection;
    unset = -1;
    if (active[1] != unset)
        SD_Call((u16)active[1]);
    town_pending_sound.sound_effect_bank = unset;
    town_pending_sound.sound_command = unset;
    town_pending_sound.stream_index = unset;
    town_pending_sound.sequence_command = unset;
    saved_effect_bank = town_sound_selection[0];
    scene_music_hold = 0;
    town_saved_sound[0] = saved_effect_bank;
    saved_command = active[1];
    saved_stream = active[2];
    saved_sequence = active[3];
    snapshot = town_saved_sound;
    snapshot[1] = saved_command;
    snapshot[2] = saved_stream;
    snapshot[3] = saved_sequence;
}
