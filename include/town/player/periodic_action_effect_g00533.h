#ifndef TOWN_PLAYER_PERIODIC_ACTION_EFFECT_G00533_H
#define TOWN_PLAYER_PERIODIC_ACTION_EFFECT_G00533_H
struct TownPlayerRecord;
/* Spawn radial effects 80 units above the player at random intervals. */

#include "shared/town_handler_entries.h"
#include "common.h"
#include "shared/position_query.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "shared/sprite_frame_state.h"
#include "town/player/coordinates.h"

#include "town/map.h"
#include "town/player/action_initializers.h"
#include "town/player/action_object.h"
#include "town/player.h"
extern IntVector3 periodic_radial_effect_spread;
extern ObjectPosition periodic_effect_position;

void update_actor_with_periodic_effect(struct TownPlayerRecord *actor, ObjectPosition *position,
                                       struct SpriteFrameState *sprite);

#endif
