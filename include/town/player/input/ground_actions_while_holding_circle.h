#ifndef TOWN_PLAYER_INPUT_GROUND_ACTIONS_WHILE_HOLDING_CIRCLE_H
#define TOWN_PLAYER_INPUT_GROUND_ACTIONS_WHILE_HOLDING_CIRCLE_H
struct TownPlayerRecord;
/* Town player updates on the ground: moving and jumping, and ending the held action when Circle is released. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/position_query.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town/player/coordinates.h"

struct SpriteFrameState;

#include "town/player/action_object.h"

void update_actor_ground_and_input(struct TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void update_player_until_circle_release_or_stop(struct TownPlayerRecord *player, ObjectPosition *position,
                                                struct SpriteFrameState *sprite);
void update_player_until_circle_release(struct TownPlayerRecord *player, ObjectPosition *position,
                                        struct SpriteFrameState *sprite);

#endif
