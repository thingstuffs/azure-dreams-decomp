#ifndef DUNGEON_EFFECT_SCREEN_TIMED_TILE_EFFECT_H
#define DUNGEON_EFFECT_SCREEN_TIMED_TILE_EFFECT_H

#include "common.h"

struct ObjectPosition;
struct SpriteFrameState;

struct CentralChildEffectState;

void update_timed_tile_effect(struct CentralChildEffectState *body, struct ObjectPosition *unused_position,
                              struct SpriteFrameState *sprite);

#endif
