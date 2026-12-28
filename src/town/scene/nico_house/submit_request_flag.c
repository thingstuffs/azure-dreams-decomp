#include "common.h"
#include "town/scene/event/position_response_data.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"

/* Return the id's special data when it has some, else submit the request with the shared data and return the
 * selected response. */
void *get_high_anchor_or_second_nico_house_response(SceneObjectSet *request_id, s32 unused, s32 flag_id) {
    u8 *special_data = get_nico_house_response_for_high_anchor(flag_id);

    if (special_data == 0) {
        return update_entry_flags_and_get_response(nico_house_request_position_entries, scene_event_required_flags, request_id, flag_id);
    }
    return special_data;
}
