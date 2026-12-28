#include "town/data.h"
/* Installs shared scene state, updates scene flags, and reads the scene's clamped state value. */
#include "script_symbols.h"
#include "town/scene/hooks/init_sbs09_scene.h"
#include "town/player/state.h"


/* Sets up the sbs09 scene: its object sets, a high_display_best_score of at least 20, and F_sbs09_pad05 and pad06
 * cleared. */
void init_sbs09_scene(void) {
    TownResourceContext *town_state;
    GameState *field_base;
    s32 field_value;

    town_state = town_scene_root;
    field_base = town_state->town_state;
    field_value = field_base->high_display_best_score;
    sbs09_active_sets[0] = sbs09_object_sets;
    if (field_value < 20) {
        field_base->high_display_best_score = 20;
    }
    clear_script_flag_bit(F_sbs09_pad05);
    clear_script_flag_bit(F_sbs09_pad06);
}

/* In init_sbs09_scene, field_value is read into an s32 before the separate global store, to match the
 * original. */

s16 get_clamped_town_state_field(void) {
    return town_scene_root->town_state->high_display_best_score;
}
