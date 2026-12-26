#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"


/* Whether the item in the hands of the player has this kind and id. */
s32 is_held_item(s32 item_kind, s32 item_id) {
    const u8 *item_key;

    item_key = town_scene_root->services->plt_carry_on_chk_ext(0);
    if (item_key == NULL) {
        return 0;
    } else {
        return item_key[1] == item_kind &&
               item_key[0] == item_id;
    }
}
