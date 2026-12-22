#ifndef DUNGEON_MENU_CALLBACKS_API_H
#define DUNGEON_MENU_CALLBACKS_API_H

#include "common.h"

/* Functions and data declared for other files. */
struct InactiveTypeTwelveObjectBody;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/menu/callback_position_updates_g00373.h"
void update_viewport_transition(struct InactiveTypeTwelveObjectBody *transition, struct ObjectPosition *center, struct SpriteFrameState *render_params, int *context);

#endif
