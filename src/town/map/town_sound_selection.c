/* Sound selection. */
#include "slus/map_state.h"
#include "town/map/town_sound_selection.h"
#include "town/map.h"
#include "town/shop.h"
#include "engine/audio.h"

/* Copy the selected table pair into output halfwords 2 and 3. */
void copy_selected_sound_pair(TownPendingSound *output) {
    s32 pair_index;
    u16 *pair_table;
    u16 *pair;

    pair_index = get_monster_hut_size_index();
    pair_table = fallback_sound_pairs;
    pair = pair_table + (pair_index * 2);
    output->stream_index = pair[0];
    output->sequence_command = pair[1];
}

/* Special sequence_command values select a source for the stream and sequence pair. */
enum TownSoundMusicSource {
    TOWN_SOUND_REUSE_SAVED = -4, /* Copy the previously saved stream and sequence into the new selection */
    TOWN_SOUND_USE_FALLBACK = -2, /* Select the stream and sequence pair for the current monster hut size */
};

/* Builds a four-value town entry result using table data or a fallback lookup. */
TownPendingSound *build_town_sound_selection(s32 unused, s32 map_index) {
    s32 entry_index;
    s16 sequence_command;
    TownPendingSound *output;
    MapSoundSetting *copy_entries;
    TownPendingSound *copy_dest;

    town_sound_selection_scratch.sound_effect_bank = TOWN_SOUND_UNSET;
    output = &town_sound_selection_scratch;
    output->sound_command = TOWN_SOUND_UNSET;
    output->stream_index = TOWN_SOUND_UNSET;
    output->sequence_command = TOWN_SOUND_UNSET;

    if (map_runtime_state.scene_selector != SCENE_PLACE) {
        entry_index = map_index;
    } else {
        MapSoundSetting *entries;
        MapSoundSetting *entry;

        entry_index = find_sound_entry_or_terminator_index(map_index);
        entries = map_sound_settings;

        entry = &entries[entry_index];
        if (entry->map_index != 0) {
            town_sound_selection_scratch.sound_effect_bank = entry->sound_effect_bank;
            output->sound_command = entry->sound_command;
            sequence_command = entry->sequence_command;
            switch (sequence_command) {
            case TOWN_SOUND_REUSE_SAVED:
                output->stream_index = town_saved_sound.stream_index;
                output->sequence_command = town_saved_sound.sequence_command;
                break;
            case TOWN_SOUND_USE_FALLBACK:
                copy_selected_sound_pair(output);
                break;
            default: {
                MapSoundSetting *found_entry;

                copy_dest = &town_sound_selection_scratch;
                copy_entries = map_sound_settings;
                found_entry = &copy_entries[entry_index];
                copy_dest->stream_index = found_entry->stream_index;
                copy_dest->sequence_command = found_entry->sequence_command;
            } break;
            }
            return &town_sound_selection_scratch;
        }
    }
    copy_selected_sound_pair(output);
    return &town_sound_selection_scratch;
}

/* Loads a four-value record and applies the pending override to its first value. */
void load_town_sound_selection(void) {
    TownPendingSound *selection;
    TownPendingSound *active;

    SD_Call(AUDIO_STOP_EFFECTS);
    drain_audio_commands_and_service_channels();
    SD_Call(AUDIO_STOP_CD);
    drain_audio_commands_and_service_channels();
    audio_load_sound_effect_bank(2);
    load_sound_set(SOUND_SET_TOWN);

    selection = build_town_sound_selection(map_runtime_state.scene_selector, map_runtime_state.map_index);
    town_sound_selection.sound_effect_bank = selection->sound_effect_bank;
    active = &town_sound_selection;
    active->sound_command = selection->sound_command;
    active->stream_index = selection->stream_index;
    active->sequence_command = selection->sequence_command;

    if (town_pending_sound.sound_effect_bank == TOWN_SOUND_CLEAR) {
        town_pending_sound.sound_effect_bank = TOWN_SOUND_UNSET;
        town_sound_selection.sound_effect_bank = TOWN_SOUND_UNSET;
    }
    if (town_pending_sound.sound_effect_bank != TOWN_SOUND_UNSET) {
        town_sound_selection.sound_effect_bank = town_pending_sound.sound_effect_bank;
    }
    if (town_sound_selection.sound_effect_bank != TOWN_SOUND_UNSET) {
        audio_load_sound_effect_bank(town_sound_selection.sound_effect_bank);
    }
}

/* Apply pending selections, update playback, and save the active state. */
void apply_town_sound_selection(void) {
    u16 saved_command;
    u16 saved_stream;
    u16 saved_sequence;
    TownPendingSound *pending;
    TownPendingSound *active;
    TownPendingSound *previous;
    TownPendingSound *snapshot;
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

    active = &town_sound_selection;
    stream_index_or_command = active->stream_index;
    if (stream_index_or_command != unset) {
        previous = &town_saved_sound;
        if (previous->stream_index != stream_index_or_command) {
            SD_Call(AUDIO_STOP_SEQUENCE);
            drain_audio_commands_and_service_channels();
            load_sound_stream_and_sound_set(active->stream_index, SOUND_SET_TOWN);
            if (active->sequence_command != unset) {
                stream_index_or_command = (u16)active->sequence_command;
                SD_Call(stream_index_or_command);
            }
        } else if (active->sequence_command != unset) {
            if (previous->sequence_command != active->sequence_command) {
                SD_Call(AUDIO_STOP_SEQUENCE);
                drain_audio_commands_and_service_channels();
                stream_index_or_command = (u16)active->sequence_command;
                SD_Call(stream_index_or_command);
            } else if (scene_music_hold == SCENE_MUSIC_FREE) {
                SD_Call(AUDIO_STOP_SEQUENCE);
                drain_audio_commands_and_service_channels();
                stream_index_or_command = (u16)active->sequence_command;
                SD_Call(stream_index_or_command);
            }
        } else {
            SD_Call(AUDIO_STOP_SEQUENCE);
            drain_audio_commands_and_service_channels();
        }
    } else {
        SD_Call(AUDIO_STOP_SEQUENCE);
        drain_audio_commands_and_service_channels();
        if (active->sequence_command != stream_index_or_command) {
            stream_index_or_command = (u16)active->sequence_command;
            SD_Call(stream_index_or_command);
        }
    }

    active = &town_sound_selection;
    unset = TOWN_SOUND_UNSET;
    if (active->sound_command != unset)
        SD_Call((u16)active->sound_command);
    town_pending_sound.sound_effect_bank = unset;
    town_pending_sound.sound_command = unset;
    town_pending_sound.stream_index = unset;
    town_pending_sound.sequence_command = unset;
    saved_effect_bank = town_sound_selection.sound_effect_bank;
    scene_music_hold = SCENE_MUSIC_FREE;
    town_saved_sound.sound_effect_bank = saved_effect_bank;
    saved_command = active->sound_command;
    saved_stream = active->stream_index;
    saved_sequence = active->sequence_command;
    snapshot = &town_saved_sound;
    snapshot->sound_command = saved_command;
    snapshot->stream_index = saved_stream;
    snapshot->sequence_command = saved_sequence;
}
