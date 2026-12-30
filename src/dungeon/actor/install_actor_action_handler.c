#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/callback.h"
#include "dungeon/actor/motion.h"

/* Moves the pushed volcano rock; when the push is over and no floor trap starts, update_volcano_rock_turn takes
 * over. */
void update_pushed_volcano_rock(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_volcano_rock_turn;
    }
}
