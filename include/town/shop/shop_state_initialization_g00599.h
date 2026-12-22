#ifndef TOWN_SHOP_SHOP_STATE_INITIALIZATION_G00599_H
#define TOWN_SHOP_SHOP_STATE_INITIALIZATION_G00599_H
/* Shop state initialization declarations. */

#include "common.h"
#include "engine/message/controller.h"
#include "town/shop/display_objects.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/object.h"

#include "town/shop/paged_selection_refresh_g00598.h"


void advance_dispatch_when_countdown_expires(GridMenuObject *state_data);

typedef struct ShopMenu {
    GridMenuObject grid;
    u8 *resume_script;
    ScriptReturnStack returns;
} ShopMenu;

/* Functions defined in this file. */
void save_shop_script_state(struct ShopMenu *shop);
void restore_shop_script_state(struct ShopMenu *shop);
void *open_shop(s32 unused, s32 primary_param, s32 secondary_param, DungeonItemEntry *items);

#endif
