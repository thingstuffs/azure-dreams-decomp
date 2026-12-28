#ifndef FRONTEND_LIBCARD_CALLBACKS_API_H
#define FRONTEND_LIBCARD_CALLBACKS_API_H
struct ObjectPosition;

#include "common.h"

struct MenuDisplayNode;
struct CardSlotMenuState;
s32 card_boot_render_panel_hierarchy(void *body, struct ObjectPosition *position, struct MenuDisplayNode *node);

#endif
