#ifndef TOWN_SHOP_MONSTER_STATUS_OPENING_G00633_H
#define TOWN_SHOP_MONSTER_STATUS_OPENING_G00633_H
struct ShopFirstCallbackObject;
/* Adjust the icons and panel height for five ticks, then build the display and idle. */

#include "town/shop/object.h"
#include "common.h"
#include "shared/widget_views.h"






extern u8 monster_status_spacing_counts[];
#include "town/shop/monster_status_display_chains_g00632.h"


void layout_monster_status_entries(ItemMenuPart **parts, s32 display_mode);
void advance_monster_status_opening(struct ShopFirstCallbackObject *status);

#endif
