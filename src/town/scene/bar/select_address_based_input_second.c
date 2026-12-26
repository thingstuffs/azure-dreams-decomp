#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"


/* Return bar_pad06_message when query 0x930 succeeds, otherwise null. */
char *select_address_based_input(struct SceneObjectSet *unused_set, s32 unused_index) {
    char *result;

    if (get_script_flag_mask(F_sbs32_pad06) == 0) {
        result = 0;
    } else {
        result = bar_pad06_message;
    }
    return result;
}
