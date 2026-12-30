#include "shared/town_building_ids.h"
#include "town/map/building_grid.h"
#include "shared/game_state.h"
#include "town/map/building_cursor_input.h"
#include "common.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "town/menu.h"
#include "town/data.h"
#include "town/map/building_display_data.h"
#include "town/menu/window.h"

/* Draws the active town entry and its state-dependent overlays. */
void place_active_building_and_rebuild_spawns(u16 *grid) {
    Event6 *quad_texture;
    Event6 *quad_textures;
    u8 *draw_state;
    s32 entry_kind;
    s32 draw_x;
    s16 draw_kind;

    reset_script_rect_list();
    draw_state = town_map_selection_state;
    if (draw_state[MAP_SELECTION_BUILDING] != 0) {
        u32 row_index;
        s32 final_x;
        s32 final_y;

        draw_x = draw_state[MAP_SELECTION_X];
        entry_kind = town_map_variants[draw_state[MAP_SELECTION_BUILDING]].tile_entry;
        draw_kind = entry_kind;
        blit_indexed_tile_block_with_origin(draw_x, draw_state[MAP_SELECTION_Y], draw_kind, grid);
        if (draw_kind == 0x26) {
            switch (GAME_STATE->building_slots[TOWN_LOT_VIVIAN_WALK][BUILDING_SLOT_CURRENT]) {
            case TOWN_BUILDING_CASINO:
                blit_tile_block_with_origin(46, 36, map_entry_kind_38_slot_31_value_6_tiles, grid);
                break;
            case TOWN_BUILDING_GYM:
                blit_tile_block_with_origin(46, 36, map_entry_kind_38_slot_31_value_8_tiles, grid);
                break;
            case TOWN_BUILDING_ARCADE:
                blit_tile_block_with_origin(46, 36, map_entry_kind_38_slot_31_value_9_tiles, grid);
                break;
            case TOWN_BUILDING_THEATER:
                blit_tile_block_with_origin(46, 36, map_entry_kind_38_slot_31_value_11_tiles, grid);
                break;
            case TOWN_BUILDING_BOWLING_ALLEY:
                blit_tile_block_with_origin(46, 36, map_entry_kind_38_slot_31_value_12_tiles, grid);
                break;
            }

            if (TOWN_BUILDING_LIBRARY == GAME_STATE->building_slots[TOWN_LOT_LIBRARY][BUILDING_SLOT_CURRENT]) {
                blit_tile_block_with_origin(64, 12, map_entry_kind_38_slot_18_overlay_tiles, grid);
            }
            if (GAME_STATE->building_slots[TOWN_LOT_FOUNTAIN][BUILDING_SLOT_CURRENT] == TOWN_BUILDING_FOUNTAIN) {
                blit_tile_block_with_origin(14, 14, map_entry_kind_38_slot_16_overlay_tiles, grid);
            }
        } else if (draw_kind == 0x27) {
            s32 building_id;

            building_id = GAME_STATE->building_slots[TOWN_LOT_FOUNTAIN][BUILDING_SLOT_CURRENT];
            if (TOWN_BUILDING_FOUNTAIN == building_id) {
                blit_tile_block_with_origin(56, 14, map_entry_kind_39_slot_16_overlay_tiles, grid);
            }
        }
        quad_textures = town_building_quad_textures;
        quad_texture = entry_kind + quad_textures;
        if (quad_texture->texture_page != 0) {
            set_texture_quad_32_uv(quad_texture->texture_page, quad_texture->palette,
                                   quad_texture->texture_u, quad_texture->texture_v);
        }

        final_x = town_map_selection_state[MAP_SELECTION_X];
        final_y = town_map_selection_state[MAP_SELECTION_Y];
        row_index = town_map_selection_state[MAP_SELECTION_BUILDING];
        append_scaled_rect_to_script_list(final_x, final_y, town_map_variants[row_index].slot_width,
                                          town_map_variants[row_index].slot_height,
                                          &town_map_variants[row_index].position_entry);
    }
    create_town_spawn_and_camera_controller();
}
