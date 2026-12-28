
struct ObjectNodeHeader;
#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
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



/* Leave the map screen and release the two attached objects. */
void end_ghosh_scene_and_relink_familiars(void)
{
    s32 i;
    ActorRecord *object;
    ActorRecord *actor;

    actor = NODE_BODY(ghosh_actor_node);
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    dungeon_floor_flags &= ~FLOOR_PLAYER_SURVIVES;
    GAME_STATE->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    restore_action_log_data_pointer();
    func_8016E264();

    for (i = 0; i < 2; i++) {
        object = dungeon_player_actor->tail.player.familiars[i];
        if (object != 0) {
            insert_node_before_primary_actor(NODE_HEADER(object));
        }
    }
}
