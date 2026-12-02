#include "common.h"
#include "shared/game_state.h"

#include "engine/message/data.h"
#include "engine/object.h"
#include "slus/data.h"
#include "slus/map_state.h"
#include "slus/gp_d92c_owned.h"
#include "slus.h"
#include "town/map/variant_data.h"
#include "town/map.h"
#include "town/shop/position_object_initialization_g01134.h"

typedef struct InputRecord {
    s16 scene_selector;
    s16 map_index;
    u16 x_offset;
    u16 y_offset;
    void *descriptor;
    MapChangeCallback callback;
    u16 facing_index;
    u16 alternate;
} InputRecord;


/* Updates the runtime state from an input record and invokes its callback. */
void change_map(InputRecord *input)
{
    TownRectangle *entry;
    s16 *sound_selection;
    MapRuntimeState *state;
    void *descriptor;
    MapChangeCallback callback;
    u16 entry_index;

    enqueue_unlinked_item_entries();
    map_runtime_state.previous_scene_selector = map_runtime_state.scene_selector;
    map_change_state.previous_scene_selector = map_runtime_state.scene_selector;
    map_runtime_state.previous_map_index = map_runtime_state.map_index;
    map_change_state.previous_map_index = map_runtime_state.map_index;
    map_change_state.scene_selector = input->scene_selector;
    entry_index = input->map_index;
    map_change_state.map_index = entry_index;
    town_map_variant = entry_index;
    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence). */
    do {
    } while (0);

    if (input->scene_selector == 11) {
        entry = &town_building_records[input->map_index].position_entry;
    } else {
        entry = &town_map_variants[input->map_index].position_entry;
    }

    sound_selection = build_town_sound_selection(map_change_state.scene_selector,
                                                 map_change_state.map_index);
    if (sound_selection[2] == town_saved_stream_index &&
        sound_selection[3] == town_saved_sequence_command) {
        scene_music_hold = 1;
    }

    state = &map_change_state;
    callback = input->callback;
    state->position = entry;
    state->callback = callback;
    state->x_offset = input->x_offset;
    state->y_offset = input->y_offset;
    state->facing_angle = town_facing_angles[input->facing_index & 3];
    state->alternate = input->alternate;
    descriptor = input->descriptor;
    if (descriptor != 0) {
        if (state->scene_selector != 12) {
            state->next_descriptor = &map_change_optional_resource_descriptor;
        } else {
            state->next_descriptor = descriptor;
        }
    }

    if (map_change_state.callback != 0) {
        map_change_state.callback(state, descriptor);
    }

    request_scene_state_with_parameters(input->scene_selector,
                  (s16)(entry->x_offset +
                        (input->x_offset + entry->origin_x)),
                  (s16)(entry->y_offset +
                        (input->y_offset + entry->origin_y)),
                  0, runtime_transition_flags_alias[0] ^ 1);

    GAME_STATE->log.head.flags &= 0xFFFD;
    {
        s32 check_result = has_active_script_handler(&runtime_script_state);
        if (check_result != 0) {
            map_change_pending[0] = 1;
        } else {
            map_change_pending[0] = 0;
        }
        D_8006AE18[0] = 0;
    }
}
