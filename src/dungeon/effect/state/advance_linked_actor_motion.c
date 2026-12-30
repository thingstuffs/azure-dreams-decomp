#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/state.h"

/* Moves the pushed item disguise; when the push is over, update_manoeva_item_disguise_and_fade takes over. */
void update_pushed_manoeva_item_disguise(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_manoeva_item_disguise_and_fade;
    }
}
