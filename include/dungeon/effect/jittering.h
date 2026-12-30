#ifndef DUNGEON_EFFECT_JITTERING_H
#define DUNGEON_EFFECT_JITTERING_H

#include "common.h"

struct ObjectNodeHeader;
struct ObjectPosition;
struct SpritePartCommand;

struct ObjectNodeHeader *create_jittering_effect(struct ObjectNodeHeader *previous, s32 x, s32 y, s32 z,
                                                 struct ObjectPosition *position, struct SpritePartCommand *command,
                                                 s16 blend_selector, struct ObjectPosition *anchor, s32 phase);

#endif
