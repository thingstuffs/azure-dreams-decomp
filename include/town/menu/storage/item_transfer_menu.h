#ifndef TOWN_MENU_STORAGE_ITEM_TRANSFER_MENU_H
#define TOWN_MENU_STORAGE_ITEM_TRANSFER_MENU_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/item_menu.h"
#include "town/shop/storage_menu.h"
#include "town/shop/item_menu_actions.h"
#include "town/shop/storage_page.h"

void handle_item_move_menu_input(ItemMenuInputObject *menu);
extern void release_carried_item_menu(ObjectNodeHeader *);
extern void release_storage_owner_menu(ObjectNodeHeader *object);
#include "engine/object/linked_sprite_display.h"
#include "town/map.h"

void collect_storage_item_pointers(DungeonItemEntry **entries, s32 entry_count);
DungeonItemEntry **create_item_pointer_list(ItemMenuInputObject *menu);
void write_back_item_table(ItemMenuInputObject *menu);
void init_item_list_group(ItemMenuInputObject *menu);
ObjectNodeHeader *open_twin_souko(s32 option);

#endif
