#include "shared/item_ids.h"
#include "script_symbols.h"
#include "town/scene/condition_responses.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event_buffer_data.h"
#include "town/data.h"


/* Selects a byte array based on the current state and condition checks. */
u8 *select_town_response_data(void) {
    if (get_script_flag_mask(Ftt_pad89) != 0) {
        return town_response_pad89_override;
    }
    if (scene_response_enabled != 0) {
        if (is_held_item(ITEM_KIND_TOWN_ITEM, ITEM_CHAPPIE) != 0) {
            return town_response_record_match;
        }
        return town_response_no_record_match;
    }
    return scene_event_buffer;
}
