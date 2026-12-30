
struct ObjectNodeHeader;
#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "engine/script.h"
#include "dungeon/system/restore_actor_script_data.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/level.h"
#include "shared/actor_action_flags.h"
#include "shared/action_log_codes.h"

/* End Beldo's script: clear its pending action and the playback flags, put the familiars back into the actor ring and
 * call restore_actor_script. */
void end_beldo_script_and_restore_familiars(void) {
    s32 familiar_index;
    ActorRecord *familiar;
    ActorRecord *body;

    familiar_index = 0;
    body = NODE_BODY(beldo_actor_node);
    body->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    GAME_STATE->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    restore_action_log_data_pointer();
    body->tail.scratch.beldo_large.script_active = 0;
    do {
        familiar = dungeon_player_actor->actor.tail.player.familiars[familiar_index];
        if (familiar != NULL) {
            insert_node_before_primary_actor(NODE_HEADER(familiar));
        }
        familiar_index++;
    } while (familiar_index < 2);
    call_script(restore_actor_script);
}
