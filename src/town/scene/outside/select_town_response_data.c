#include "shared/item_ids.h"
#include "script_symbols.h"
#include "town/scene/condition_responses.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event_buffer_data.h"
#include "town/data.h"


/* Returns the Ftt_pad89 override if set; else, when responses are enabled, one by whether Chappie is held, or the
 * event buffer. */
u8 *select_town_response_by_pad89_and_chappie(void) {
    if (get_script_flag_mask(Ftt_pad89) != 0) {
        return town_response_pad89_override;
    }
    if (scene_response_enabled != 0) {
        if (is_held_item(ITEM_KIND_TOWN_ITEM, ITEM_CHAPPIE) != 0) {
            return town_response_holding_chappie;
        }
        return town_response_without_chappie;
    }
    return scene_event_buffer;
}
