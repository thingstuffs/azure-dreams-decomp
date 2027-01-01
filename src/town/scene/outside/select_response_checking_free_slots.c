#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/scene/map_entry_responses.h"

/* Returns the response for the speaker; Selfi gives the no-free-slots response while the item list is full. */
u8 *select_response_checking_free_slots(struct SceneObjectSet *request, s32 unused, s32 person_id) {
    ScenePositionEntry *data_base;
    u8 *result;

    data_base = town_map_free_slot_check_response_entries;
    result = update_entry_flags_and_get_response(data_base, scene_dispatch_required_flags, request, person_id);
    if (person_id == TOWN_PERSON_SELFI) {
        if (get_remaining_town_item_capacity_d() != 0) {
            return result;
        }
        return town_map_no_free_slots_response;
    }
    resolve_entry_flag(data_base, request, person_id);
    return result;
}
