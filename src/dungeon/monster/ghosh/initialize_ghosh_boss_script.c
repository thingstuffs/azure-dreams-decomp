#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "shared/action_log_codes.h"
#include "dungeon/level/floor_flags.h"

/* Activate the boss script and reset the two linked entries.
 * Copy the first word without assuming alignment, then point the log
 * at the original byte stream for subsequent reads.
 */
void initialize_ghosh_boss_script(void)
{
    GameState *state_page;
    s32 entry_index;
    ActorRecord *state_data;
    ObjectNodeHeader *entry_header;

    ghosh_command_stream = ghosh_boss_default_command_stream;
    state_data = NODE_BODY(ghosh_boss_node);
    ghosh_command_ticks = 0;

    state_data->tail.scratch.ghosh_boss.script_active = 1;
    state_data->tail.scratch.ghosh_boss.boss_active = 1;

    __builtin_memcpy(GAME_STATE->log.entries, ghosh_boss_script_log_data, sizeof ghosh_boss_script_log_data);

    state_page = GAME_STATE;
    dungeon_floor_flags |= FLOOR_PLAYER_SURVIVES;
    state_page->log.head.cursor = 0;
    state_page->log.head.repeat = 0;
    state_page->log.head.length = 0;
    state_page->log.data = ghosh_boss_script_log_data;
    state_page->log.head.flags = (state_page->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;

    for (entry_index = 0; entry_index < 2; entry_index++) {
        ActorRecord *entry = dungeon_actor_ring_anchor->tail.player.familiars[entry_index];

        if (entry != 0) {
            clear_actor_pending_update_markers(entry);
            unlink_entity_node(dungeon_actor_ring_anchor->tail.player.familiars[entry_index]);
            entry_header = NODE_HEADER(dungeon_actor_ring_anchor->tail.player.familiars[entry_index]);
            *(u32 *)&entry_header->update_callback |= NODE_CALLBACK_RUNS;
        }
    }
}
