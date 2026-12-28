#include "shared/actor_status_ids.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/input.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "dungeon/player.h"
#include "engine/entity.h"
#include "shared/actor_status_flags.h"

/* Gives the player back the input handler that fits: the frog one, the carrying one or the normal one. */
void restore_player_control_callback(void *target_data, ActorRecord *actor) {
    ActorRecord *target = target_data;


    if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
        target->action_callback.player_handler = update_actor_commands_and_facing;
    } else {

        s32 source_flags;
        source_flags = actor->creature.state_flags;
        source_flags &= ACTOR_CARRYING;
        if (source_flags != 0) {
            target->action_callback.player_handler = handle_carrying_player_input;
        } else {

            PlayerActionHandler default_dispatch;
            default_dispatch = handle_player_input;
            target->action_callback.player_handler = default_dispatch;
        }
    }
}
