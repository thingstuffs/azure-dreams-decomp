#include "shared/item_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/monster_ids.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

void give_and_equip_event15_kewne(void) {
    DungeonItemEntry *item;
    TownResourceContext *root;
    TownServiceTable *services;
    unsigned char slot;

    town_scene_root->services->load_name_window(0);
    item = town_scene_root->services->set_item_w0(MONSTER_KEWNE, ITEM_KIND_FAMILIAR, 0, 0);
    root = town_scene_root;
    slot = item->flags & ~(ITEM_UNIDENTIFIED | ITEM_CURSED);
    services = root->services;
    item->flags = slot;
    /* BYTES: root is reused for the game state; a state pointer of its own swaps two registers before the call. */
    root = (TownResourceContext *)root->town_state;
    /* BYTES: root is reused for the game state; a state pointer of its own swaps two registers before the call. */
    services->copy_monster_to_slot(0, item, &((GameState *)root)->item_monsters[slot], 1);
    town_scene_root->services->equip_item(MONSTER_KEWNE, 0x13);
    town_scene_root->services->set_packed_flag(2, 1);
}
