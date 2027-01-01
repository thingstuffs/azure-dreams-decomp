#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo.h"
#include "shared/action_log_codes.h"

/* Starts playback of the chosen Beldo entry script as a scripted scene, from its beginning. */
void start_scene_script(s32 entry_index) {
    GameState *game = GAME_STATE;

    game->log.head.cursor = 0;
    game->log.head.repeat = 0;
    game->log.head.write_index = 0;
    game->log.head.flags = (game->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;
    game->log.active_entries = beldo_entry_log_script_pointers[entry_index];
}
