#include "town/scene/milestone_rewards.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/shop/object.h"


/* Give the map gift once: if Ftt_pad79 is clear and a slot is free, set it, add the item and return the gift
 * response; else the unavailable one. */
s32 *give_gift_once_and_select_response(SceneObjectSet *unused_set, s32 unused_index, s32 unused_code) {
    if (get_script_flag_mask(Ftt_pad79) == 0) {
        if (count_free_item_slots() != 0) {
            set_script_flag_bit(Ftt_pad79);
            append_town_item(&town_map_gift_item_descriptor);
            return &town_map_gift_item_response;
        }
    }
    return &town_map_gift_unavailable_response;
}
