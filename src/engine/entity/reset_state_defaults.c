#include "common.h"
#include "shared/game_state.h"

#include "engine/entity.h"

/* Enable blending, clear town and dungeon money and tower entries, and reset story mode, item flags, map view and
 * camera settings. */
void reset_money_and_view_defaults(void)
{
    GameState *globals_base = GAME_STATE;

    GAME_STATE->options.blend_enabled = 1;
    GAME_STATE->town_money = 0;
    GAME_STATE->unk_2D68 = 0;
    GAME_STATE->carry.dungeon_money = 0;
    GAME_STATE->tower_entry_count = 0;
    reset_story_mode_and_item_flags();
    GAME_STATE->map_view.corner.parts.x = 0xD5;
    globals_base->map_view.corner.parts.y = 0x38;
    globals_base->map_view.size.parts.x = 0x6B;
    globals_base->map_view.size.parts.y = 0x70;
    GAME_STATE->map_view.center_x = 0x100;
    GAME_STATE->map_view.center_y = 0x78;
    GAME_STATE->map_view.scale = 0x4000;
    GAME_STATE->camera_depth_index = 0;
    GAME_STATE->camera_pitch_index = 0;
    GAME_STATE->unk_20A4 = 0;
}
