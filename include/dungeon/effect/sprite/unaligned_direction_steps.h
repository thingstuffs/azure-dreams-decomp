#ifndef DUNGEON_EFFECT_SPRITE_UNALIGNED_DIRECTION_STEPS_H
#define DUNGEON_EFFECT_SPRITE_UNALIGNED_DIRECTION_STEPS_H
#include "common.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite/directional_entries.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "engine/graphics/sprite_animation.h"
/* The overlays copy their eight-direction step tables whole, with unaligned word transfers. */
typedef SpriteDirectionSteps UnalignedDirectionSteps __attribute__((aligned(1)));
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/system.h"
#endif
