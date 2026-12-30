#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event_buffer_data.h"
#include "town/scene/position_entries.h"

#include "shared/object_node.h"

/* Returns the person's response. Issac's follows the scene 00 flags; the first visit sets
 * Ftt_fkoya_isaku_scene00_first. */
u8 *select_town_map_response_for_issac(SceneObjectSet *set, s32 unused, s32 person_id) {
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
        result = update_entry_flags_and_get_response(town_map_state_dependent_response_entries,
                                                     scene_dispatch_required_flags, set, person_id);
    }
    return result;
}
