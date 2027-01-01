#include "common.h"
#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/condition_responses.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/record_queries.h"
#include "town/shop.h"
#include "town/shop/object.h"

/* Chooses the response around the gift that is given once.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Give the map gift once: if Ftt_pad79 is clear and a slot is free, set it, add the item and return the gift
 * response; else the unavailable one. */
u8 *give_gift_once_and_select_response(SceneObjectSet *unused_set, s32 unused_index, s32 unused_code) {
    if (get_script_flag_mask(Ftt_pad79) == 0) {
        if (get_remaining_town_item_capacity_d() != 0) {
            set_script_flag_bit(Ftt_pad79);
            append_town_item(&town_map_gift_item_descriptor);
            return town_map_gift_item_response;
        }
    }
    return town_map_gift_unavailable_response;
}

/* Returns one response while script flag Ftt_pad80 is set and another while it is clear. */
u8 *select_response_by_tt_pad80(void) {
    if (get_script_flag_mask(Ftt_pad80) != 0) {
        return town_pad80_query_set_response;
    }
    return town_pad80_query_clear_response;
}

/* Try the one-time gift for Issac. For everyone else choose the response by Ftt_pad80. */
u8 *select_gift_response_or_fallback(SceneObjectSet *set, s32 entry_index, s32 person_id) {
    u8 *response;

    if (person_id != TOWN_PERSON_ISSAC) {
        response = select_response_by_tt_pad80();
    } else {
        response = give_gift_once_and_select_response(set, entry_index, TOWN_PERSON_ISSAC);
    }
    return response;
}
