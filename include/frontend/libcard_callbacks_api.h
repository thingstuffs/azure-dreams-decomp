#ifndef FRONTEND_LIBCARD_CALLBACKS_API_H
#define FRONTEND_LIBCARD_CALLBACKS_API_H

#include "common.h"

struct CardDisplayNode;
struct CardSlotMenuState;
s16 card_boot_render_panel_hierarchy(void *body, s32 unused_arg, struct CardDisplayNode *node);

#endif
