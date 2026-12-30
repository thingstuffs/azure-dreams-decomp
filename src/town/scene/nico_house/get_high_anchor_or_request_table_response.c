#include "common.h"
#include "town/scene/event/position_response_data.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/position_entries.h"

/* Returns the special reply for this ID if there is one (get_nico_house_response_for_high_anchor), else applies the
 * entry's flags with the shared conditions and returns the reply of the request table. */
u8 *get_high_anchor_or_request_table_response(SceneObjectSet *set, s32 unused, s32 person_id) {
    u8 *special_data = get_nico_house_response_for_high_anchor(person_id);

    if (special_data == NULL) {
        return update_entry_flags_and_get_response(nico_house_request_position_entries, scene_event_required_flags, set,
                                                   person_id);
    }
    return special_data;
}
