#include "shared/actor_status_ids.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/input.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "dungeon/player.h"
#include "engine/entity.h"
#include "shared/actor_status_flags.h"

/* Selects the target dispatch pointer from the source type and flags. */
void restore_player_control_callback(void *target_data, ActorRecord *actor) {
    s32 type_match;
    ActorRecord *target = target_data;


    type_match = get_entity_effect_value(actor, STATUS_FROG) << 16;
    if (type_match != 0) {
        target->action_callback.player_handler = update_actor_commands_and_facing;
    } else {

        s32 source_flags;
        source_flags = actor->flags1C;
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
