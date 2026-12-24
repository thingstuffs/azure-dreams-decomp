#ifndef DUNGEON_OVL_18BE820_H
#define DUNGEON_OVL_18BE820_H
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/transform.h"

/* Advances arcing motion and rotation, then flags completion when the duration expires. */

void advance_arcing_effect_motion(TransformArcSpriteBody *body, ObjectPosition *motion, SpriteFrameState *sprite);
#endif
