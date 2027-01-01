#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "shared/game_state.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/data.h"
#include "shared/action_log_codes.h"

/* Start scripted playback for Beldo and reset the log and effect sequence. Unlink each of the player's two familiars
 * that is present. */
void start_beldo_scene_unlink_familiars(void) {
    GameState *game = GAME_STATE;
    ActorRecord *actor = NODE_BODY(beldo_active_entity);
    s16 slot;

    actor->tail.scratch.beldo.script_active = 1;
    beldo_command_ticks = 0;
    game->log.head.cursor = 0;
    game->log.head.repeat = 0;
    game->log.head.write_index = 0;
    game->log.head.flags = (game->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;
    game->log.active_entries = beldo_entry_log_script_pointers[3];
    beldo_effect_stream = beldo_effect_scripts[0];
    actor->tail.scratch.beldo.script_index = 0;

    for (slot = 0; slot < 2; slot++) {
        ActorRecord *familiar = dungeon_player_actor->actor.tail.player.familiars[slot];

        if (familiar != NULL) {
            ObjectNodeHeader *node;

            unlink_entity_node(familiar);
            node = NODE_HEADER(dungeon_player_actor->actor.tail.player.familiars[slot]);
            *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        }
    }
}
