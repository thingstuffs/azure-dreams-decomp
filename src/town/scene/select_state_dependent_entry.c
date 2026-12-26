#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event_buffer_data.h"
#include "town/scene/position_entries.h"

#include "shared/object_node.h"

/* Selects an entry pointer, with state-dependent alternatives for entry 0x1E. */
void *select_state_dependent_entry(SceneObjectSet *table_index, s32 unused, s32 person_id) {
    void *result;

    if (person_id == TOWN_PERSON_ISSAC) {
        if (get_script_flag_mask(Ftt_fkoya_isaku_scene00_first) != 0) {
            if (get_script_flag_mask(Ftt_fkoya_isaku_scene00_ok) != 0) {
                result = town_map_isaku_scene_ok_response;
            } else {
                result = town_map_isaku_scene_pending_response;
            }
        } else {
            result = scene_event_buffer;
            set_script_flag_bit(Ftt_fkoya_isaku_scene00_first);
        }
    } else {
        result = apply_entry_position(town_map_state_dependent_response_entries, scene_dispatch_context, table_index, person_id);
    }
    return result;
}
