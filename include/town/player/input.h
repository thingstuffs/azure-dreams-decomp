#ifndef TOWN_PLAYER_INPUT_H
#define TOWN_PLAYER_INPUT_H
#include "town/player/record.h"
struct SpriteFrameState;
struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/player/input/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/entity.h"


/* dispatch_actor_input_actions.c */

/* initialize_input_driven_scene_object.c */
void initialize_input_driven_scene_object(struct TownPlayerRecord *outputData, ObjectPosition *state, struct SpriteFrameState *setupValue);

/* update_actor_input_actions.c */
void update_actor_input_actions(TownPlayerRecord *context, ObjectPosition *entity, struct SpriteFrameState *sprite);

/* update_actor_input_and_interaction.c */

void dispatch_actor_input_actions(struct TownPlayerRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite);

void update_actor_input_and_interaction(struct TownPlayerRecord *action_state, ObjectPosition *actor, struct SpriteFrameState *sprite);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void update_town_object_from_input(struct TownPlayerRecord *player, ObjectPosition *object, struct SpriteFrameState *sprite);

#endif
