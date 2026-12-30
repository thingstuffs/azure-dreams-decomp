#ifndef TOWN_MENU_EFFECT_CALLBACKS_API_H
#define TOWN_MENU_EFFECT_CALLBACKS_API_H
#include "common.h"

/* Pulse the sprite scale until the timer expires, then restore unit scale. */
struct TownObjectRecord;
struct SpriteFrameState;
void update_three_axis_scale_effect(struct TownObjectRecord *object, s32 unused_1, s32 unused_2,
                                    struct SpriteFrameState *sprite);

#endif
