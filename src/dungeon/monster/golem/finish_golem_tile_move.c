#include "common.h"
#include "dungeon/monster/golem.h"
#include "dungeon/actor.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "dungeon/actor/position.h"

/* When Golem finishes moving to a tile, spend MP, advance status timers and check for a trap. Unless a trap goes
 * off, restore its action handler and clear its height offset. */
void finish_golem_tile_move(ActorRecord *action_entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(action_entity, position, sprite, actor) != 0) {
        spend_actor_mp(actor, 5);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            action_entity->action_callback.handler = update_golem_actor_behavior;
            action_entity->height_offset.value = 0;
        }
    }
}
