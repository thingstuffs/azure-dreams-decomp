#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "shared/action_log_codes.h"
#include "dungeon/level/floor_flags.h"

/* Starts Selfi's script and log playback, turns on player survival and unlinks the familiars. Copy the first word
 * without assuming alignment; later reads use the original bytes.
 */
void start_selfi_scene_and_unlink_familiars(void) {
    GameState *game;
    s32 familiar_index;
    ActorRecord *boss_actor;
    ObjectNodeHeader *familiar_node;

    ghosh_command_stream = ghosh_boss_default_command_stream;
    boss_actor = NODE_BODY(ghosh_boss_node);
    ghosh_command_ticks = 0;

    boss_actor->tail.scratch.ghosh_boss.script_active = GHOSH_SCRIPT_ACTIVE;
    boss_actor->tail.scratch.ghosh_boss.boss_active = 1;

    __builtin_memcpy(GAME_STATE->log.entries, ghosh_boss_script_log_data, sizeof ghosh_boss_script_log_data);

    game = GAME_STATE;
    dungeon_floor_flags |= FLOOR_PLAYER_SURVIVES;
    game->log.head.cursor = 0;
    game->log.head.repeat = 0;
    game->log.head.write_index = 0;
    game->log.active_entries = ghosh_boss_script_log_data;
    game->log.head.flags = (game->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;

    for (familiar_index = 0; familiar_index < 2; familiar_index++) {
        ActorRecord *familiar = dungeon_player_actor->actor.tail.player.familiars[familiar_index];

        if (familiar != NULL) {
            clear_actor_pending_update_markers(familiar);
            unlink_entity_node(dungeon_player_actor->actor.tail.player.familiars[familiar_index]);
            familiar_node = NODE_HEADER(dungeon_player_actor->actor.tail.player.familiars[familiar_index]);
            *(u32 *)&familiar_node->update_callback |= NODE_CALLBACK_RUNS;
        }
    }
}
