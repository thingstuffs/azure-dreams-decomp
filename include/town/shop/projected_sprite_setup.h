#ifndef INCLUDE_TOWN_SHOP_PROJECTED_SPRITE_SETUP_H
#define INCLUDE_TOWN_SHOP_PROJECTED_SPRITE_SETUP_H

#include "common.h"

struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;

void init_animated_town_sprite_c(struct TownObjectRecord *object, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);
void init_animated_town_sprite_d(struct TownObjectRecord *object, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);

#endif
