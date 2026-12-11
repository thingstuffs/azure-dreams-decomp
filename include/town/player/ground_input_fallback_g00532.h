#ifndef TOWN_PLAYER_GROUND_INPUT_FALLBACK_G00532_H
#define TOWN_PLAYER_GROUND_INPUT_FALLBACK_G00532_H
struct TownPlayerRecord;
/* shared declarations for ground input fallback. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800938A0. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/position_query.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town/player/coordinates.h"

struct SpriteFrameState;

void initialize_actor_action_state(struct TownPlayerRecord *object, struct ObjectPosition *state, struct SpriteFrameState *sprite);
/* extern */
void initialize_action_object(struct TownPlayerRecord *record, struct ObjectPosition *ptr, struct SpriteFrameState *sprite);
/* extern */
/* extern */
/* extern */
extern void init_input_action_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Functions defined in this translation unit. */
void update_actor_ground_and_input(struct TownPlayerRecord *controller, ObjectPosition *actor, struct SpriteFrameState *sprite);
void update_and_fallback_on_input(struct TownPlayerRecord *value, ObjectPosition *context, struct SpriteFrameState *sprite);
void update_input_and_fallback_action(struct TownPlayerRecord *value, ObjectPosition *input_a, struct SpriteFrameState *sprite);

#endif
