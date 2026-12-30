#ifndef TOWN_PLAYER_INPUT_H
#define TOWN_PLAYER_INPUT_H
#include "town/player/record.h"
struct SpriteFrameState;
struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/player/input/. */

#include "common.h"
#include "shared/entity.h"

/* update_actor_input_actions.c */
void update_actor_input_actions(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* dispatch_actor_input_actions.c */
void dispatch_actor_input_actions(struct TownPlayerRecord *actor, ObjectPosition *position,
                                  struct SpriteFrameState *sprite);

/* update_actor_input_and_interaction.c */
void update_actor_input_and_interaction(struct TownPlayerRecord *action_state, ObjectPosition *position,
                                        struct SpriteFrameState *sprite);

/* While steering the jump, check Cross before switching to the fall at the apex. */
void steer_rising_player_and_check_throw(struct TownPlayerRecord *player, ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

#endif
