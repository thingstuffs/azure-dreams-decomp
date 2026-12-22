#ifndef TOWN_PLAYER_INPUT_H
#define TOWN_PLAYER_INPUT_H
#include "town/player/record.h"
struct SpriteFrameState;
struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/player/input/. */

#include "common.h"
#include "shared/entity.h"


/* dispatch_actor_input_actions.c */

/* initialize_input_driven_scene_object.c */

/* update_actor_input_actions.c */
void update_actor_input_actions(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* update_actor_input_and_interaction.c */

void dispatch_actor_input_actions(struct TownPlayerRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite);

void update_actor_input_and_interaction(struct TownPlayerRecord *action_state, ObjectPosition *motion, struct SpriteFrameState *sprite);

/* Functions and data declared for other files. */
void update_town_object_from_input(struct TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite);

#endif
