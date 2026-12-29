#ifndef TOWN_PLAYER_CALLBACKS_API_H
#define TOWN_PLAYER_CALLBACKS_API_H
struct TownPlayerRecord;
#include "common.h"

/* Move to the adjusted Y target over the remaining ticks, then resume input. */
#include "shared/entity.h"
void advance_player_toward_target(struct TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite);

#endif
