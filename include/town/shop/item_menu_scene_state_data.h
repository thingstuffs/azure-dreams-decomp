#ifndef TOWN_SHOP_ITEM_MENU_SCENE_STATE_DATA_H
#define TOWN_SHOP_ITEM_MENU_SCENE_STATE_DATA_H

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_menu.h"

/* Three-word town item-menu request and phase state at 0x80110EB8. */
extern ItemMenuSceneState item_menu_scene_state;

extern s32 (*item_menu_entry_callbacks[])(DungeonItemEntry *);
extern DungeonItemEntry monster_shop_goods_list_header;

#endif
