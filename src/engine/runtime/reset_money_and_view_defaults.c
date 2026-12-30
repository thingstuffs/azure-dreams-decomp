#include "common.h"
#include "shared/game_state.h"

#include "engine/entity.h"

/* Enable blending, clear town and dungeon money and tower entries, and reset story mode, item flags, map view and
 * camera settings. */
void reset_money_and_view_defaults(void) {
    GameState *globals_base = GAME_STATE;

    GAME_STATE->options.blend_enabled = 1;
    GAME_STATE->town_money = 0;
    GAME_STATE->unk_2D68 = 0;
    GAME_STATE->carry.dungeon_money = 0;
    GAME_STATE->tower_entry_count = 0;
    reset_story_mode_and_item_flags();
    GAME_STATE->map_view.corner.parts.x = 213;
    globals_base->map_view.corner.parts.y = 56;
    globals_base->map_view.size.parts.x = 107;
    globals_base->map_view.size.parts.y = 112;
    GAME_STATE->map_view.center_x = 256;
    GAME_STATE->map_view.center_y = 120;
    GAME_STATE->map_view.scale = 0x4000;
    GAME_STATE->camera_depth_index = 0;
    GAME_STATE->camera_pitch_index = 0;
    GAME_STATE->unk_20A4 = 0;
}
