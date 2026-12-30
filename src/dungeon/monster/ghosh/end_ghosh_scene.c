#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sys_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"
#include "shared/game_state.h"
#include "shared/action_log_codes.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/monster/beldo.h"



/* End Ghosh's script: clear its pending action, the player's protection from death and the playback flags, and point
 * the action log back at its first entry. */
void end_ghosh_scene(void) {
    ActorRecord *actor;
    GameState *game = GAME_STATE;

    actor = NODE_BODY(ghosh_actor_node);
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    dungeon_floor_flags &= ~FLOOR_PLAYER_SURVIVES;
    game->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    restore_action_log_data_pointer();
    remove_scene_actor();
}
