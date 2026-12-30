
struct ObjectNodeHeader;
#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/level.h"
#include "shared/actor_action_flags.h"
#include "shared/action_log_codes.h"
#include "dungeon/monster/beldo.h"

/* End Beldo's scripted scene: clear its pending action and the playback flags and put the familiars back into the
 * actor ring. */
void finish_multi_form_actor_sequence(void) {
    s32 i;
    ActorRecord *familiar;
    ActorRecord *actor;

    actor = NODE_BODY(beldo_actor_node);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    GAME_STATE->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    restore_action_log_data_pointer();
    remove_scene_actor();
    for (i = 0; i < 2; i++) {
        familiar = dungeon_player_actor->actor.tail.player.familiars[i];
        if (familiar != NULL) {
            insert_node_before_primary_actor(NODE_HEADER(familiar));
        }
    }
}
