#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"

/* When linked motion finishes, check for a floor trap. A positive result hands the next update to
 * update_idle_actor_turn. */
void update_linked_motion_and_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_idle_actor_turn;
    }
}
