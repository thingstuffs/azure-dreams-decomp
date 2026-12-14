#ifndef DUNGEON_OVL_18BE820_H
#define DUNGEON_OVL_18BE820_H
#include "common.h"
#include "m2c_compat.h"
#include "shared/object_flags.h"
#include "dungeon/effect/transform.h"

/* Advances arcing motion and rotation, then flags completion when the duration expires. */
s32 rsin(s32 angle);

void advance_arcing_effect_motion(TransformArcSpriteBody *state, ObjectPosition *motion, SpriteFrameState *sprite);
#endif
