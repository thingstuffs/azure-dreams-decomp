#include "common.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "slus.h"

/* Gets the code's bundle, refreshing for code 0x38, and initializes callback state on success. */
SpriteBundle *begin_sprite_resource_load(s32 packed_code, s32 *callback_state)
{
    s16 code = (s16)packed_code;
    SpriteBundle *bundle;

    if (code == 0x38) {
        mark_sprite_resources_for_purge();
        clear_marked_slot_entries();
    }
    bundle = prepare_uncached_sprite_resource(code);
    if (bundle != 0) {
        *callback_state = 0;
        Control_CD(0xFF, set_flag_and_return_success, callback_state);
    }
    return bundle;
}
