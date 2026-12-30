#ifndef DUNGEON_SPELL_DEOROCK_ADVANCE_ARCING_EFFECT_MOTION_H
#define DUNGEON_SPELL_DEOROCK_ADVANCE_ARCING_EFFECT_MOTION_H
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/spell/deorock/storm_wall_sprites.h"

/* Advances the arcing motion and rotation and removes the effect once elapsed is greater than duration. */

void update_arcing_effect_motion(TransformArcSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite);
#endif
