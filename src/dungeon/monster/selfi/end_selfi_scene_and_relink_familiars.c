
struct ObjectNodeHeader;
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sys_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "shared/game_state.h"
#include "shared/action_log_codes.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/monster/beldo.h"

/* End the script with Selfi: clear Selfi's pending action, the player's protection from death and the playback flags,
 * and put familiars back in the actor ring. */
void end_selfi_scene_and_relink_familiars(void) {
    s32 i;
    ActorRecord *familiar;
    ActorRecord *selfi;
    GameState *game = GAME_STATE;

    selfi = NODE_BODY(ghosh_boss_node);
    /* BUG: nothing checks that ghosh_boss_node is set. With a null node the AND below reaches the halfword at
     * 0x00000066; on PS1 the low 64 KB is mapped kernel RAM, so the store does not fault and only clears bit 15. The
     * reason why the node is null here is not known: the script's release of the scripted actor clears
     * ghosh_scripted_actor, not this node. */
    selfi->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    dungeon_floor_flags &= ~FLOOR_PLAYER_SURVIVES;
    game->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    restore_action_log_data_pointer();
    remove_scene_actor();

    for (i = 0; i < 2; i++) {
        familiar = dungeon_player_actor->actor.tail.player.familiars[i];
        if (familiar != NULL) {
            insert_node_before_primary_actor(NODE_HEADER(familiar));
        }
    }
}
