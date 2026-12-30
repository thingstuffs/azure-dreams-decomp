#ifndef TOWN_SHOP_MONSTER_STATUS_MONSTER_STATUS_OPENING_H
#define TOWN_SHOP_MONSTER_STATUS_MONSTER_STATUS_OPENING_H
struct ShopFirstCallbackObject;
/* Adjust the icons and panel height for five ticks, then build the display and idle. */

#include "town/shop/object.h"
#include "common.h"
#include "shared/widget_views.h"






extern u8 monster_status_spacing_counts[];
#include "town/shop/monster_status/monster_status_display_chains.h"


void layout_monster_status_entries(ItemMenuPart **parts, s32 opening_step);
void advance_monster_status_opening(struct ShopFirstCallbackObject *status);

#endif
