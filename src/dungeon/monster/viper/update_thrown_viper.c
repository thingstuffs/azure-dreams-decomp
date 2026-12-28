#include "dungeon/actor.h"
#include "dungeon/monster/turn_dispatch.h"
#include "dungeon/monster/viper.h"

/* Runs update_thrown_actor_travel and gives Viper back to its turn handler when the flight is over. The other
 * monsters look for a floor trap under them first. */
void update_thrown_viper(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_thrown_actor_travel(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
