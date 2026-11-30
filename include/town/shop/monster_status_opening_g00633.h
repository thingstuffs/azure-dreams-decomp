#ifndef TOWN_SHOP_MONSTER_STATUS_OPENING_G00633_H
#define TOWN_SHOP_MONSTER_STATUS_OPENING_G00633_H
struct ShopFirstCallbackObject;
/* Advance monster status opening and display spacing: shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B8E20, CL:town/func_800B8E78. */

#include "town/shop/object.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/widget_views.h"


/* extern */
int read_display_spacing_word(int);
/* extern */
s32 read_display_spacing_byte();
/* extern */
void set_monster_status_panel_height();
/* extern */
extern u8 D_80089344[];
#include "town/shop/monster_status_display_chains_g00632.h"


/* Functions defined in this translation unit. */
void layout_monster_status_entries(ItemMenuPart **parts, s32 display_mode);
void advance_monster_status_opening(struct ShopFirstCallbackObject *object);

#endif
