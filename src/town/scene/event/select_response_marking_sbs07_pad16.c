#include "town/scene/flags/event_checks.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/library_scene_data.h"


/* Select a data array based on flag 0x507, setting the flag on first use. */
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
