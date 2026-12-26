#ifndef TOWN_SHOP_SHOP_RECORD_PROCESSING_G00608_H
#define TOWN_SHOP_SHOP_RECORD_PROCESSING_G00608_H
/* Shop record processing declarations. */

#include "common.h"
#include "sdk/libgpu_types.h"

struct ColorCommand;
union CommandSlot;
struct ShopPanelCommands;

extern const RECT shop_panel_rect_spec;

/* Functions defined in this file. */
void initialize_shop_display_records(union CommandSlot *slot, const RECT *rect);
void build_shop_panel_records(struct ShopPanelCommands *panel);

#endif
