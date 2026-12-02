#ifndef TOWN_SHOP_SHOP_RECORD_PROCESSING_G00608_H
#define TOWN_SHOP_SHOP_RECORD_PROCESSING_G00608_H
/* Shop record processing declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B3110. */

#include "common.h"
#include "m2c_compat.h"
#include "sdk/libgpu_types.h"

struct ColorCommand;
struct ShopPanelCommands;

extern const RECT shop_panel_rect_spec;

/* Functions defined in this translation unit. */
void initialize_shop_display_records(struct ColorCommand *quad, const RECT *rect);
void build_shop_panel_records(struct ShopPanelCommands *panel);

#endif
