#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/pulunpa.h"

/* When linked movement ends without triggering a trap, resume the alternate or ordinary behaviour according to the
 * variant flag. A further place of this source does the same for the thrown monster. */
void update_pushed_pulunpa(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        if (body->action_data.pulunpa.alternate_variant != 0) {
            body->action_callback.handler = update_pulunpa_turn;
        } else {
            body->action_callback.handler = dispatch_monster_actions_without_special;
        }
    }
}
