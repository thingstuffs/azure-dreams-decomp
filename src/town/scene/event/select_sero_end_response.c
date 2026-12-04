#include "town/scene/event_lookup_data.h"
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
            return D_8001F4E2;
        }
        set_current_entry_script_flag();
        set_script_flag_bit(F_sero_end);
        return D_8001E6F8;
    }
    if (eventCode == 0x44) {
        return D_8001F4CD;
    }
    return 0;
}
