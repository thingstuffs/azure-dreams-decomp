#include "town/map/building_grid_g00638.h"
#include "shared/game_state.h"
#include "town/map/map_cursor_input_g00641.h"
#include "common.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "town/menu.h"
#include "town/data.h"
#include "town/map/building_display_data.h"



/* Draws the active town entry and its state-dependent overlays. */
void initialize_building_scene_objects(u16 *draw_param) {
    Event6 *event;
    Event6 *event_table;
    u8 *draw_state;
    s32 entry_kind;
    s32 draw_x;
    s16 draw_kind;
    u32 overlay_index;

    reset_script_rect_list();
    draw_state = town_map_selection_state;
    if (draw_state[6] != 0) {
        u32 row_index;
        s32 final_x;
        s32 final_y;

        draw_x = draw_state[0];
        entry_kind = town_map_variants[draw_state[6]].entry_kind;
        draw_kind = entry_kind;
        blit_indexed_tile_block_with_origin(draw_x, draw_state[1], draw_kind, draw_param);
        if (draw_kind == 0x26) {
            overlay_index = GAME_STATE->building_slots[31][0] - 6;
            switch (overlay_index) {
            case 0:
                blit_tile_block_with_origin(0x2E, 0x24, map_entry_kind_38_slot_31_variant_0_tiles, draw_param);
                break;
            case 2:
                blit_tile_block_with_origin(0x2E, 0x24, map_entry_kind_38_slot_31_variant_2_tiles, draw_param);
                break;
            case 3:
                blit_tile_block_with_origin(0x2E, 0x24, map_entry_kind_38_slot_31_variant_3_tiles, draw_param);
                break;
            case 5:
                blit_tile_block_with_origin(0x2E, 0x24, map_entry_kind_38_slot_31_variant_5_tiles, draw_param);
                break;
            case 6:
                blit_tile_block_with_origin(0x2E, 0x24, map_entry_kind_38_slot_31_variant_6_tiles, draw_param);
                break;
            }

            if (7 == GAME_STATE->building_slots[18][0]) {
                blit_tile_block_with_origin(0x40, 0xC, map_entry_kind_38_slot_18_overlay_tiles, draw_param);
            }
            if (GAME_STATE->building_slots[16][0] == 5) {
                blit_tile_block_with_origin(0xE, 0xE, map_entry_kind_38_slot_16_overlay_tiles, draw_param);
            }
        } else if (draw_kind == 0x27) {
            s32 status_c4;

            status_c4 = GAME_STATE->building_slots[16][0];
            if (5 == status_c4) {
                blit_tile_block_with_origin(0x38, 0xE, map_entry_kind_39_slot_16_overlay_tiles, draw_param);
            }
        }
        event_table = town_building_events_by_kind;
        event = entry_kind + event_table;
        if (event->texture_page != 0) {
            set_texture_quad_32_uv(event->texture_page, event->palette,
                          event->texture_u, event->texture_v);
        }

        final_x = town_map_selection_state[0];
        final_y = town_map_selection_state[1];
        row_index = town_map_selection_state[6];
        append_scaled_rect_to_script_list(final_x, final_y,
                      town_map_variants[row_index].rect_width, town_map_variants[row_index].rect_height,
                      &town_map_variants[row_index].position_entry);
    }
    create_entry_builder_controller();
}
