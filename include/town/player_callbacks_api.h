#ifndef TOWN_PLAYER_CALLBACKS_API_H
#define TOWN_PLAYER_CALLBACKS_API_H
struct TownPlayerRecord;
#include "common.h"

/* Move to the adjusted Y target over the remaining ticks, then resume input. */
#include "shared/entity.h"
void update_player_move_to_target(struct TownPlayerRecord *player, ObjectPosition *position,
                                  struct SpriteFrameState *sprite);

#endif
