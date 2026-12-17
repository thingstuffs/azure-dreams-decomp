#include "town/scene/event_lookup_data.h"
#include "town/scene/event/map_sero_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"
#include "town/scene/object.h"
#include "town/scene/flags.h"


// Returns event-specific data, running the fallback action when the object check fails.
void *select_sero_end_response(struct TownObjectSet *object, s32 unused, s32 eventCode) {
    if (eventCode == 0x25) {
        if (get_script_flag_mask(object->entry_flag) != 0) {
            return town_map_sero_end_repeat_response;
        }
        set_current_entry_script_flag();
        set_script_flag_bit(F_sero_end);
        return town_map_sero_end_first_response;
    }
    if (eventCode == 0x44) {
        return town_map_sero_code_68_response;
    }
    return 0;
}
