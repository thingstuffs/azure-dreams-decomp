#ifndef TOWN_PLAYER_INPUT_H
#define TOWN_PLAYER_INPUT_H
#include "town/player/record.h"
struct SpriteFrameState;
struct TileObject;
/* Prototypes of the functions defined in src/town/player/input/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/entity.h"

struct S_80091260_2;

/* dispatch_actor_input_actions.c */

/* initialize_input_driven_scene_object.c */
void initialize_input_driven_scene_object(s32 **outputData, ObjectPosition *state, struct TileObject *setupValue);

/* update_actor_input_actions.c */
void update_actor_input_actions(TownPlayerRecord *context, ObjectPosition *entity, struct SpriteFrameState *sprite);

/* update_actor_input_and_interaction.c */

void dispatch_actor_input_actions(struct S_80091260_2 *actor, ObjectPosition *position, struct SpriteFrameState *sprite);

void update_actor_input_and_interaction(void *action_state, ObjectPosition *actor, struct SpriteFrameState *sprite);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void update_town_object_from_input(void *context, ObjectPosition *object, void *action_data);

#endif
