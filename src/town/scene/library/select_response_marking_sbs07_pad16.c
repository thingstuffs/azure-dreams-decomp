#include "town/scene/flags/event_checks.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/library_scene_data.h"


/* Set the indexed entry's flag, then return the pad16 first response, setting F_sbs07_pad16, or afterwards the shared
 * one. */
void *select_response_marking_sbs07_pad16(SceneObjectSet *first_input, s32 second_input) {
    void *result;

    set_indexed_entry_flag(first_input, second_input);
    if (get_script_flag_mask(F_sbs07_pad16) == 0) {
        set_script_flag_bit(F_sbs07_pad16);
        result = library_pad16_first_response;
    } else {
        result = library_pad16_shared_response;
    }
    return result;
}
