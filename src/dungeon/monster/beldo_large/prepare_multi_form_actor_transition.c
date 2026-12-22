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



/* Resets the encounter actor action, sets its transition status, and relinks up to two attached objects. */
void prepare_multi_form_actor_transition(s32 unused0, s32 unused1, s32 unused2, s32 unused3) {
    s32 i;
    ActorRecord *body;
    ActorRecord *item;
            /* The stored byte constant is held in the local one to match the original. */
    s32 one;
            /* callp is a separate local to match the original. */
    u8 *callp;

    i = 0;
    body = NODE_BODY(beldo_actor_nodes);
    body->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    GAME_STATE->log.head.flags &= 0xFFF6;
    reset_timed_sequence_data();
    body->tail.scratch.beldo_large.script_active = 0;
    body->tail.scratch.beldo_large.state = 1;
    set_or_clear_actor_status_slot(body, STATUS_SPEED, 1);
    body->tail.scratch.beldo_large.action_delay = 2;
    do {
        item = dungeon_actor_ring_anchor->tail.player.familiars[i];
        if (item != 0) {
            insert_node_before_primary_actor(NODE_HEADER(item));
        }
        i++;
    } while (i < 2);
}
