#include "common.h"
#include "shared/game_state.h"

#include "engine/message/data.h"
#include "engine/object.h"
#include "slus/data.h"
#include "slus/map_state.h"
#include "engine/scene/transition_audio_and_timing.h"
#include "slus.h"
#include "town/map/variant_data.h"
#include "town/map.h"
#include "town/map/loose_item_respawn.h"
#include "shared/action_log_codes.h"
#include "town/map/town_sound_selection.h"

/* Save the old map, prepare the destination and facing, run the optional callback and request the scene at the
 * adjusted spawn point. */
void change_map(struct InputRecord *map_request) {
    s16 *selector;
    s32 check_result;
    TownRectangle *position_entry;
    TownPendingSound *sound_selection;
    MapRuntimeState *map_change;
    CdReadCommand *descriptor;
    MapChangeCallback callback;
    u16 entry_index;

    enqueue_unlinked_item_entries();
    map_runtime_state.previous_scene_selector = map_runtime_state.scene_selector;
    map_change_state.previous_scene_selector = map_runtime_state.scene_selector;
    map_runtime_state.previous_map_index = map_runtime_state.map_index;
    map_change_state.previous_map_index = map_runtime_state.map_index;
    selector = &map_request->scene_selector;
    map_change_state.scene_selector = *selector;
    entry_index = map_request->map_index;
    map_change_state.map_index = entry_index;
    town_map_variant = entry_index;

    if (*selector == SCENE_TOWN) {
        position_entry = &town_building_records[map_request->map_index].position_entry;
    } else {
        position_entry = &town_map_variants[map_request->map_index].position_entry;
    }

    sound_selection = build_town_sound_selection(map_change_state.scene_selector,
                                                 map_change_state.map_index);
    if (sound_selection->stream_index == town_saved_stream_index &&
        sound_selection->sequence_command == town_saved_sequence_command) {
        scene_music_hold = SCENE_MUSIC_HOLD;
    }

    map_change = &map_change_state;
    callback = map_request->callback;
    map_change->position = position_entry;
    map_change->callback = callback;
    map_change->x_offset = map_request->x_offset;
    map_change->y_offset = map_request->y_offset;
    map_change->facing_angle = town_facing_angles[map_request->facing_index & TOWN_FACING_INDEX_MASK];
    map_change->no_player = map_request->no_player;
    descriptor = map_request->descriptor;
    if (descriptor != NULL) {
        if (map_change->scene_selector != SCENE_PLACE) {
            map_change->next_descriptor = &map_change_optional_resource_descriptor;
        } else {
            map_change->next_descriptor = descriptor;
        }
    }

    if (map_change_state.callback != NULL) {
        map_change_state.callback(map_change, descriptor);
    }

    request_scene_state_with_parameters(map_request->scene_selector,
                                        position_entry->x_offset +
                                            (map_request->x_offset + position_entry->origin_x),
                                        position_entry->y_offset +
                                            (map_request->y_offset + position_entry->origin_y),
                                        0, runtime_transition_flags_alias[0] ^ TOWN_ENTRY_PLACE_MAP);

    GAME_STATE->log.head.flags &= ~LOG_RESTORE;
    check_result = has_active_script_handler(&runtime_script_state);
    if (check_result != 0) {
        map_change_pending[0] = 1;
    } else {
        map_change_pending[0] = 0;
    }
    map_change_reset_state[0] = 0;
}
