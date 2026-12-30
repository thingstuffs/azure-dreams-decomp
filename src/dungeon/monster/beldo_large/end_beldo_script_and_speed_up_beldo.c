#include "shared/actor_status_ids.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo_large_data.h"

struct ObjectNodeHeader;
#include "common.h"
#include "dungeon/actor/status.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/level.h"
#include "shared/actor_action_flags.h"
#include "shared/action_log_codes.h"

/* End scripted playback, clear Beldo's pending action, apply Speed and set his action delay to two. Put both present
 * familiars back before the player in turn order. */
void end_beldo_script_and_speed_up_beldo(void) {
    s32 i;
    ActorRecord *body;
    ActorRecord *familiar;
    i = 0;
    body = NODE_BODY(beldo_actor_node);
    body->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    GAME_STATE->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    restore_action_log_data_pointer();
    body->tail.scratch.beldo_large.script_active = 0;
    body->tail.scratch.beldo_large.state = BELDO_SPEED_UP;
    set_or_clear_actor_status_slot(body, STATUS_SPEED, 1);
    body->tail.scratch.beldo_large.action_delay = 2;
    do {
        familiar = dungeon_player_actor->actor.tail.player.familiars[i];
        if (familiar != NULL) {
            insert_node_before_primary_actor(NODE_HEADER(familiar));
        }
        i++;
    } while (i < 2);
}
