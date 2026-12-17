#ifndef INCLUDE_TOWN_SHOP_PROJECTED_SPRITE_SETUP_H
#define INCLUDE_TOWN_SHOP_PROJECTED_SPRITE_SETUP_H

#include "common.h"

struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;

void initialize_projected_sprite_chain_a(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_projected_sprite_chain_b(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_projected_sprite_chain_c(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
