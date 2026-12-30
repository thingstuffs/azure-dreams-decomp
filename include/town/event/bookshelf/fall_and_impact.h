#ifndef TOWN_EVENT_BOOKSHELF_FALL_AND_IMPACT_H
#define TOWN_EVENT_BOOKSHELF_FALL_AND_IMPACT_H

#include "common.h"
#include "shared/vector.h"
#include "town/person/effects.h"

struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;

#include "town/event/bookshelf/bouncing_emote_sprites.h"
#include "shared/entity.h"

extern struct CollisionBounds raised_effect_object_bounds;

void create_paired_offset_effects(struct TownObjectRecord *owner, struct TownObjectRecord *effect, IntVector3 *origin,
                                  struct SpriteFrameState *sprite);

#endif
