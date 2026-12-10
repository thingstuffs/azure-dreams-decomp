#include "shared/actor_status_ids.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/input.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "dungeon/player.h"
#include "engine/entity.h"

/* Selects the target dispatch pointer from the source type and flags. */
void restore_player_control_callback(void *target_data, void *source) {
    ActorRecord *target = target_data;
    ActorRecord *source_actor = source;


    {
        s32 type_match;
        type_match = get_entity_effect_value(source_actor, STATUS_FROG) << 16;
        if (type_match != 0) {
            target->unk_8C.address = update_actor_commands_and_facing;
        } else {

            {
                s32 source_flags;
                source_flags = source_actor->flags1C;
                source_flags &= 0x100000;
                if (source_flags != 0) {
                    target->unk_8C.address = handle_carrying_player_input;
                } else {

                    {
                        ActorActionHandler default_dispatch;
                        default_dispatch = handle_player_input;
                        target->unk_8C.handler = default_dispatch;
                    }
                }
            }
        }
    }
}
