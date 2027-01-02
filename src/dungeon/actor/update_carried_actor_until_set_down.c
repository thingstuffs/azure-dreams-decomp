#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"

/* Moves a carried actor along; when it is set down and no floor trap starts, its turn callback takes over (that of Frog
 * here, in the further places that of their monster). One further place does the same for the thrown Frog. */
void update_carried_actor_until_set_down(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) && check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_frog_turn;
    }
}
