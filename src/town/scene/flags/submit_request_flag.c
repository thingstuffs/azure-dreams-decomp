#include "common.h"
#include "town/scene/event/position_response_data.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"

/* Return the id's special data when it has some, else submit the request with the shared data and return the
 * selected response. */
s32 submit_request_flag(TownObjectSet *request_id, s32 unused, s32 flag_id) {
    s32 *special_data = get_special_data_for_low_value_id(flag_id);

    if (special_data == 0) {
        return apply_entry_position(nico_house_request_position_entries, scene_event_lookup_context, request_id, flag_id);
    }
    /* The choice action returns a script address as a word, like apply_entry_position. */
    return (s32)special_data;
}
