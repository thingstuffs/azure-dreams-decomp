/* Sound selection. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800C3884, CL:town/func_800C38D4, PD:town/engine:800D4244, PD:town/engine:800D4260. */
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

    pair_index = find_target_index_in_list();
    pair_table = fallback_sound_pairs;
    pair = pair_table + (pair_index * 2);
    output[2] = pair[0];
    output[3] = pair[1];
}

/* Builds a four-value town entry result using table data or a fallback lookup. */
s16 *build_town_sound_selection(s32 unused, s32 index) {
    s32 entry_index;
    s16 entry_code;
    s16 *output;
    TownEntry *copy_entries;
    u16 *copy_dest;

    town_sound_selection_scratch[0] = -1;
    output = town_sound_selection_scratch;
    output[1] = -1;
    output[2] = -1;
    output[3] = -1;

    if (map_runtime_state.scene_selector != 12) {
        entry_index = index;
    } else {
        TownEntry *entries;
        TownEntry *entry;

        entry_index = find_sound_entry_or_terminator_index(index);
        entries = map_sound_settings;

        entry = &entries[entry_index];
        if (entry->map_index != 0) {
            town_sound_selection_scratch[0] = entry->sound_effect_bank;
            output[1] = entry->sound_command;
            entry_code = entry->sequence_command;
            switch (entry_code) {
            case -4:
                output[2] = town_saved_sound[2];
                output[3] = town_saved_sound[3];
                break;
            case -2:
                copy_selected_sound_pair(output);
                break;
            default:
            {
                TownEntry *found_entry;

                copy_dest = (u16 *)&D_80110004[0x31FC];
                copy_entries = (TownEntry *)&D_800D0004[0x4090];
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
    s16 *record_values;
    s16 *current_values;

    SD_Call(0x72);
    drain_audio_commands_and_service_channels();
    SD_Call(0x74);
    drain_audio_commands_and_service_channels();
    audio_load_sound_effect_bank(2);
    load_sound_set(0);

    record_values = build_town_sound_selection(map_runtime_state.scene_selector, map_runtime_state.map_index);
    town_sound_selection[0] = record_values[0];
    current_values = town_sound_selection;
    current_values[1] = record_values[1];
    current_values[2] = record_values[2];
    current_values[3] = record_values[3];

    if (town_pending_sound.sound_effect_bank == -5) {
        town_pending_sound.sound_effect_bank = -1;
        town_sound_selection[0] = -1;
    }
    if (town_pending_sound.sound_effect_bank != -1) {
        town_sound_selection[0] = town_pending_sound.sound_effect_bank;
    }
    if ((s16) town_sound_selection[0] != -1) {
        audio_load_sound_effect_bank((s16) town_sound_selection[0]);
    }
}

/* Apply pending selections, update playback, and save the active state. */
void apply_town_sound_selection(void)
{
    TownPendingSound *pending;
    s16 *active;
    s16 *previous;
    s16 *snapshot;
    s32 selection;
    s16 unset;
    u16 saved_slot_0;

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
        town_sound_command[0] = (u16)pending->sound_command;
    if (pending->stream_index != unset)
        town_stream_index[0] = (u16)pending->stream_index;
    if (pending->sequence_command != unset)
        town_sequence_command[0] = (u16)pending->sequence_command;

    active = town_sound_selection;
    selection = active[2];
    if (selection != unset) {
        previous = town_saved_sound;
        if (previous[2] != selection) {
            SD_Call(0x71);
            drain_audio_commands_and_service_channels();
            select_sound_stream(active[2], 0);
            if (active[3] != unset) {
                selection = (u16)active[3];
                SD_Call(selection);
            }
        } else if (active[3] != unset) {
            if (previous[3] != active[3]) {
                SD_Call(0x71);
                drain_audio_commands_and_service_channels();
                selection = (u16)active[3];
                SD_Call(selection);
            } else if (scene_music_hold == 0) {
                SD_Call(0x71);
                drain_audio_commands_and_service_channels();
                selection = (u16)active[3];
                SD_Call(selection);
            }
        } else {
            SD_Call(0x71);
            drain_audio_commands_and_service_channels();
        }
    } else {
        SD_Call(0x71);
        drain_audio_commands_and_service_channels();
        if (active[3] != selection) {
            selection = (u16)active[3];
            SD_Call(selection);
        }
    }

    active = town_sound_selection;
    unset = -1;
    if (active[1] != unset)
        SD_Call((u16)active[1]);
    town_pending_sound.sound_effect_bank = unset;
    {
        TownPendingSound *pending_reset = &town_pending_sound;
        pending_reset->sound_command = unset;
        pending_reset->stream_index = unset;
        pending_reset->sequence_command = unset;
    }
    saved_slot_0 = town_sound_selection[0];
    scene_music_hold = 0;
    town_saved_sound[0] = saved_slot_0;
    {
        u16 saved_slot_1 = active[1];
        u16 saved_selection = active[2];
        u16 saved_floor = active[3];
        snapshot = town_saved_sound;
        snapshot[1] = saved_slot_1;
        snapshot[2] = saved_selection;
        snapshot[3] = saved_floor;
    }
}
