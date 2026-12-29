#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/entry_requests.h"
#include "town/scene.h"


/* Returns whether every entry in a zero-terminated list passes get_script_flag_mask. */
s32 are_all_script_flags_set(s16 *flag_ids) {
    s16 *flag_cursor;

    for (flag_cursor = flag_ids; *flag_cursor != 0; flag_cursor++) {
        if (get_script_flag_mask(*flag_cursor) == 0) {
            break;
        }
    }
    return *flag_cursor == 0;
}
