#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_item_entries.h"
#include "shared/town_root.h"
#include "town/scene.h"


/* Whether the item in the hands of the player has this kind and id. */
s32 is_held_item(s32 item_kind, s32 item_id) {
    const DungeonItemEntry *item;

    item = town_scene_root->services->plt_carry_on_chk_ext(0);
    if (item == NULL) {
        return 0;
    } else {
        return item->kind == item_kind &&
               item->subtype == item_id;
    }
}
