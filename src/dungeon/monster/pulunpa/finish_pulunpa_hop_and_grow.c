#include "common.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor.h"

/* Once the hop and growth end, returns the monster to update_pulunpa_turn if it is marked for it, else to the
 * dispatch without a special. Four further places of this source end the settling on a free tile, the random warp, the
 * fade in and the fall in the same way. */
void update_pulunpa_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorActionHandler selected_action;

    if (update_actor_hop_and_grow(body, position, sprite, actor) != 0) {
        if (body->action_data.pulunpa.alternate_variant != 0) {
            selected_action = update_pulunpa_turn;
        } else {
            selected_action = dispatch_monster_actions_without_special;
        }
        body->action_callback.handler = selected_action;
    }
}
