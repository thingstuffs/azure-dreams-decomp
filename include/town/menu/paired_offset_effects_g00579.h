#ifndef TOWN_MENU_PAIRED_OFFSET_EFFECTS_G00579_H
#define TOWN_MENU_PAIRED_OFFSET_EFFECTS_G00579_H

#include "common.h"
#include "shared/vector.h"
#include "town/person/effects.h"

struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;

#include "town/menu/object/create_positioned_sprite_object_g01142.h"
#include "shared/entity.h"

extern struct CollisionBounds raised_effect_object_bounds;

void create_paired_offset_effects(struct TownObjectRecord *owner, struct TownObjectRecord *effect, IntVector3 *origin, struct SpriteFrameState *sprite);

#endif
