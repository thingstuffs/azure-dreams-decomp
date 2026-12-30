#ifndef TOWN_SHOP_SHOP_WINDOW_PAGE_CHANGE_H
#define TOWN_SHOP_SHOP_WINDOW_PAGE_CHANGE_H
/* Shop subrecord values declarations. */

#include "common.h"

struct ObjectNodeHeader;
struct ShopWindow;

void set_shop_change_indicator_color(struct ShopWindow *window, s32 new_page);

#endif
