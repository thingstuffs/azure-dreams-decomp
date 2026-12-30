#include "town/data.h"
/* Installs shared scene state, updates scene flags, and reads the scene's clamped state value. */
#include "script_symbols.h"
#include "town/scene/arcade/mole_scene_setup_and_best_score.h"
#include "town/player/state.h"


/* Sets up the sbs09 scene: its object sets, a high_display_best_score of at least 20, and F_sbs09_pad05 and pad06
 * cleared. */
void init_sbs09_scene(void) {
    TownResourceContext *root;
    GameState *game;
    s32 best_score;

    root = town_scene_root;
    game = root->town_state;
    best_score = game->high_display_best_score;
    sbs09_active_sets = sbs09_object_sets;
    if (best_score < 20) {
        game->high_display_best_score = 20;
    }
    clear_script_flag_bit(F_sbs09_pad05);
    clear_script_flag_bit(F_sbs09_pad06);
}

/* Returns high_display_best_score, which init_sbs09_scene has raised to at least 20. */

s16 get_high_display_best_score(void) {
    return town_scene_root->town_state->high_display_best_score;
}
