#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/state.h"



/* Set the state pointer to update_manoeva_item_disguise_and_fade when update_linked_actor_motion succeeds. */
void advance_linked_actor_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_manoeva_item_disguise_and_fade;
    }
}
