#ifndef FRONTEND_LIBCARD_CALLBACKS_API_H
#define FRONTEND_LIBCARD_CALLBACKS_API_H

#include "common.h"

struct CardDisplayNode;
struct CardSlotMenuState;
s16 card_boot_render_panel_hierarchy(s32 first_value, s32 second_value, struct CardDisplayNode *third_value);

#endif
