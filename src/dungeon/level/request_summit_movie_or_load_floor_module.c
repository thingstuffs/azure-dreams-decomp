/* Requests SCENE_LAST_FLOOR_MOVIE when the floor and save-state checks pass, or queues a floor module read. */
#include "script_symbols.h"
#include "dungeon/level/request_summit_movie_or_load_floor_module.h"
#include "engine/runtime.h"
#include "dungeon/actor.h"
#include "engine/resource.h"
#include "engine/cd_commands.h"
#include "script_symbols.h"
#include "shared/game_state.h"

/* On floor 40 of the story dungeon, while the ending flag is clear, asks once for the last floor movie; otherwise reads
 * level module A. */
void request_scene_or_reload_level_module_a(void) {
    GameState *game;

    if (current_scene == SCENE_DUNGEON_FLOOR) {
        game = GAME_STATE;
        if (game->dungeon_mode_state == DUNGEON_MODE_STORY && current_dungeon_floor == DUNGEON_TOP_FLOOR &&
            test_resident_bit(F_end_ending) == 0 && game->ending_requested == 0) {
            game->ending_requested = 1;
            request_scene_dispatch_state(SCENE_LAST_FLOOR_MOVIE);
            (&sprite_bundle_loaded)[0] = 0;
            return;
        }
    }
    Control_CD(CdlReadN, &level_module_read_descriptor_a, NULL);
    drain_cd_command_queue();
}

/*
 * Requests SCENE_LAST_FLOOR_MOVIE on DUNGEON_TOP_FLOOR in SCENE_DUNGEON_FLOOR when the save and resident-bit gates permit
 * it, marking the request pending. Otherwise submits and drains CD task 6.
 */
void request_ending_scene_or_load_floor_module_b(void) {
    if (current_scene == SCENE_DUNGEON_FLOOR) {
        if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY && current_dungeon_floor == DUNGEON_TOP_FLOOR &&
            test_resident_bit(F_end_ending) == 0 && GAME_STATE->ending_requested == 0) {
            GAME_STATE->ending_requested = 1;
            request_scene_dispatch_state(SCENE_LAST_FLOOR_MOVIE);
            sprite_bundle_loaded = 0;
            return;
        }
    }
    Control_CD(CdlReadN, level_module_read_descriptor_b, NULL);
    drain_cd_command_queue();
}
