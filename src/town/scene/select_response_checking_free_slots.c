#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/scene/map_entry_responses.h"


/* Processes a request by mode, returning a fallback pointer if the mode 7 check fails. */
void *select_response_checking_free_slots(struct TownObjectSet *request, s32 unused, s32 mode) {
    ScenePositionEntry *data_base;
    void *result;

    data_base = town_map_free_slot_check_response_entries;
    result = apply_entry_position(data_base, scene_dispatch_context, request, mode);
    if (mode == 7) {
        if (count_free_item_slots() != 0) {
            return result;
        }
        return town_map_no_free_slots_response;
    }
    resolve_entry_flag(data_base, request, mode);
    return result;
}
