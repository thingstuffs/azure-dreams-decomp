#ifndef TOWN_SHOP_MONSTER_STATUS_OPENING_G00633_H
#define TOWN_SHOP_MONSTER_STATUS_OPENING_G00633_H
struct ShopFirstCallbackObject;
/* Advance monster status opening and display spacing: shared declarations. */

#include "town/shop/object.h"
#include "common.h"
#include "shared/widget_views.h"






extern u8 monster_status_spacing_counts[];
#include "town/shop/monster_status_display_chains_g00632.h"


/* Functions defined in this file. */
void layout_monster_status_entries(ItemMenuPart **parts, s32 display_mode);
void advance_monster_status_opening(struct ShopFirstCallbackObject *status);

#endif
