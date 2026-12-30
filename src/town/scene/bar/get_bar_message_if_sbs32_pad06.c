#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Return bar_pad06_message while F_sbs32_pad06 is set, otherwise null. */
u8 *get_bar_message_if_sbs32_pad06(struct SceneObjectSet *unused_set, s32 unused_index) {
    u8 *result;

    if (get_script_flag_mask(F_sbs32_pad06) == 0) {
        result = NULL;
    } else {
        result = bar_pad06_message;
    }
    return result;
}
