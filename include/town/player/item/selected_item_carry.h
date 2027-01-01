#ifndef TOWN_PLAYER_ITEM_SELECTED_ITEM_CARRY_H
#define TOWN_PLAYER_ITEM_SELECTED_ITEM_CARRY_H
struct TownPlayerRecord;
/* Checks whether the player can take the selected inventory item out and carry it. */

#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "shared/dungeon_item_entries.h"
#include "shared/fixed_vector.h"
#include "town/shop/item_menu_scene_state_data.h"

/* The selected item follows the position and three reserved words. */
typedef struct {
    FixedVector3 position;
    u8 padC[0xC];
    DungeonItemEntry item;
} TownSelectionWork;

#include "town/player/item.h"
#include "slus/data.h"
#include "town/player/action_initializers.h"
#include "town/shop.h"
extern s32 count_live_item_links(void);
extern u8 town_drop_place_rejected_message[];
extern u8 town_drop_item_limit_message[];
extern u8 town_drop_monster_rejected_message[];
extern u8 town_monster_entries_full_message[];
extern u8 town_special_range_item_rejected_message[];
#include "town/menu/indexed_effect_vectors_g00583.h"

s32 is_item_drop_refused_on_map(void);
#include "town/player.h"
void check_and_carry_selected_item(void);

#endif
