#ifndef TOWN_SHOP_RESOURCE_ENTRY_INITIALIZATION_G01156_H
#define TOWN_SHOP_RESOURCE_ENTRY_INITIALIZATION_G01156_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/item_menu.h"
#include "town/shop/storage_menu.h"
#include "town/shop/item_menu_actions.h"
#include "town/shop/storage_page.h"

void handle_item_move_menu_input(ItemMenuInputObject *menu);
extern void func_800B3A80(ObjectNodeHeader *);
extern void release_storage_owner_menu(ObjectNodeHeader *object);
#include "slus/gp_shared_8099c.h"
#include "town/map.h"

void collect_storage_item_pointers(DungeonItemEntry **entries, s32 entry_count);
DungeonItemEntry **allocate_item_pointer_list(ItemMenuInputObject *menu);
void write_back_item_table(ItemMenuInputObject *menu);
void init_item_list_group(ItemMenuInputObject *menu);
void * open_twin_souko(s32 option);

#endif
