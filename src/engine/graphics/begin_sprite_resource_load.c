#include "common.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "shared/monster_ids.h"
#include "slus.h"
#include "engine/cd_commands.h"

/* Gets the code's bundle, refreshing for the large Beldo, and initializes callback state on success. */
SpriteBundle *begin_sprite_resource_load(s32 packed_code, s32 *callback_state)
{
    s16 code = packed_code;
    SpriteBundle *bundle;

    if (code == MONSTER_BELDO_LARGE) {
        mark_sprite_resources_for_purge();
        clear_marked_slot_entries();
    }
    bundle = prepare_uncached_sprite_resource(code);
    if (bundle != 0) {
        *callback_state = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_flag_and_return_success, callback_state);
    }
    return bundle;
}

/* Set the pointed-to flag and return one. */
int set_flag_and_return_success(int *flag)
{
    *flag = 1;
    return 1;
}
