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



/* Leave the map screen: clear the three display flags and tear the screen down. */
void leave_map_screen_and_clear_flags(void) {
    ActorRecord *actor;
    GameState *state = GAME_STATE;

    actor = NODE_BODY(ghosh_actor_node);
    actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    dungeon_floor_flags &= ~FLOOR_PLAYER_SURVIVES;
    state->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    reset_timed_sequence_data();
    func_8016E264();
}
