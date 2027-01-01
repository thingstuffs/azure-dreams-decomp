#ifndef TOWN_SHOP_SHOP_MENU_LIFECYCLE_AND_SCRIPT_STATE_H
#define TOWN_SHOP_SHOP_MENU_LIFECYCLE_AND_SCRIPT_STATE_H
/* Shop state initialization declarations. */

#include "common.h"
#include "engine/message/controller.h"
#include "town/shop/display_objects.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/object.h"

#include "town/shop/shop_grid_selection_and_paging.h"

void update_shop_input_delay(GridMenuObject *grid);

typedef struct ShopMenu {
    GridMenuObject grid;
    u8 *resume_script;
    ScriptReturnStack returns;
} ShopMenu;

void save_shop_script_state(struct ShopMenu *shop);
void restore_shop_script_state(struct ShopMenu *shop);
struct ObjectNodeHeader *open_shop(s32 unused, s32 price_mode, s32 multi_select_mode, DungeonItemEntry *items);

#endif
