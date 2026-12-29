#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/pulunpa.h"

/* When linked movement ends without triggering a trap, resume the alternate or ordinary behaviour according to the
 * variant flag. */
void finish_pulunpa_linked_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, motion, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        if (body->action_data.bytes[3] != 0) {
            body->action_callback.handler = update_pulunpa_behavior;
        } else {
            body->action_callback.handler = dispatch_monster_actions_without_special;
        }
    }
}
