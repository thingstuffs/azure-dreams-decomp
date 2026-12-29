#include "common.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"




#include "dungeon/monster/saber.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"

/* Walks Saber to its tile; on arrival spends the step's MP, ticks its statuses and, after the floor trap check,
 * returns it to its behavior. */
void walk_monster_to_tile_and_reset_height(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_arg) {
    void *sprite_alias = sprite;
    void *actor = actor_arg;

    if (update_actor_movement_to_tile(entity, motion, sprite_alias, actor_arg) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite_alias, actor) > 0) {
            entity->action_callback.handler = saber_behavior_entry;
            entity->height_offset.value = 0;
        }
    }
}
