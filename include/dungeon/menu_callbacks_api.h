#ifndef DUNGEON_MENU_CALLBACKS_API_H
#define DUNGEON_MENU_CALLBACKS_API_H

#include "common.h"

struct MapViewportTransition;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/hud/display_updates.h"
void update_viewport_transition(struct MapViewportTransition *transition, struct ObjectPosition *center,
                                struct SpriteFrameState *sprite, int *unused_context);

#endif
