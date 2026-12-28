#include "common.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor.h"



/* Once the hop and growth end, returns the monster to update_pulunpa_behavior if it is marked for it, else to the
 * dispatch without a special. */
void finish_pulunpa_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorActionHandler selected_action;

    if (update_actor_hop_and_grow(body, motion, sprite, actor) != 0) {
        if (body->action_data.bytes[3] != 0) {
            selected_action = update_pulunpa_behavior;
        } else {
            selected_action = dispatch_monster_actions_without_special;
        }
        body->action_callback.handler = selected_action;
    }
}
