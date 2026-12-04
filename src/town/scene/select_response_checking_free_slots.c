#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/shop.h"

extern ScenePositionEntry town_map_free_slot_check_response_entries[];

/* Processes a request by mode, returning a fallback pointer if the mode 7 check fails. */
s32 select_response_checking_free_slots(struct TownObjectSet *request, s32 unused, s32 mode) {
    struct TownObjectSet *saved_request = request;
    s32 saved_mode;
    ScenePositionEntry *data_base;
    s32 result;

    saved_mode = mode;
    data_base = town_map_free_slot_check_response_entries;
    result = apply_entry_position(data_base, scene_dispatch_context, saved_request, saved_mode);
    if (saved_mode == 7) {
        if (count_free_item_slots() != 0) {
            return result;
        }
        return (s32)town_map_no_free_slots_response;
    }
    resolve_entry_flag(data_base, saved_request, saved_mode);
    return result;
}
