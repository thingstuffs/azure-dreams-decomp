#include "town/minigame/keima.h"
#include "town/minigame/state.h"
#include "town/minigame/dispatch.h"
#include "shared/object_node.h"
#include "engine/text.h"
#include "sdk/libc.h"
#include "engine/node/allocation.h"
#include "town/minigame.h"
#include "town/data.h"
#include "town/minigame/position.h"

typedef struct {
    TextGlyphBody label;      /* 0x00 */
    MenuLineBody box;           /* 0x30 */
    KeimaGridHeadings headings;    /* 0x58 */
    KeimaPayoutBuffers payouts;    /* 0x68 */
} Screen;                          /* 0x80 */

/* baken_uriba: Draw a labeled grid with triangular entries of row and column products. */
void baken_uriba(void) {
    Screen screen;
    ObjectNodeHeader *allocation;
    KeimaSelectionMenu *menu;
    s32 grid_index;
    s32 row_index;
    s32 value_index;

    menu = NULL;
    screen.headings = race_track_runner_header_labels;
    screen.payouts = race_track_payout_cell_text_buffers;
    allocation = alloc_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (allocation != NULL) {
        menu = NODE_BODY(allocation);
        allocation->update_callback = update_race_track_bet_menu;
    }

    screen.label.x = 20;
    screen.label.y = 20;
    screen.label.blend_mode = BLEND_RATE_ADD_QUARTER;
    screen.label.clut = CLUT_ID(0, GLYPH_CLUT_ROW);
    screen.label.flags = 0;
    screen.label.color = COLOR_NEUTRAL;
    screen.label.text = race_track_payout_grid_heading_message;
    screen.label.state = 0;
    screen.label.owner = menu;
    create_text_sprite_object(remove_race_track_menu_text_on_close, &screen.label);

    grid_index = 2;
    while (grid_index >= 0) {
        screen.label.x = (grid_index * 40) + 72;
        screen.label.text = screen.headings.labels[grid_index];
        create_text_sprite_object(remove_race_track_menu_text_on_close, &screen.label);
        grid_index--;
    }

    screen.label.x = 32;
    for (grid_index = 2; grid_index >= 0; grid_index--) {
        screen.label.y = (grid_index * 16) + 36;
        screen.label.text = screen.headings.labels[grid_index + 1];
        create_text_sprite_object(remove_race_track_menu_text_on_close, &screen.label);
    }

    screen.box.panel.x = 16;
    screen.box.panel.y = 16;
    screen.box.panel.width = 160;
    screen.box.panel.height = 64;
    screen.box.panel.blend_mode = BLEND_RATE_SUBTRACT;
    screen.box.panel.flags = MENU_LINE_SEMI_TRANS;
    screen.box.panel.color = 0x00606060;
    screen.box.state = KEIMA_PANEL_WAIT_CLOSE;
    screen.box.owner = menu;
    create_menu_line_object(fade_keima_panel_when_menu_closes, &screen.box);

    screen.box.panel.y = 18;
    screen.box.panel.width = 1;
    screen.box.panel.height = 60;
    screen.box.panel.blend_mode = BLEND_RATE_HALF;
    screen.box.panel.flags = MENU_LINE_SEMI_TRANS;
    screen.box.panel.color = COLOR_NEUTRAL;
    screen.box.state = 0;
    screen.box.owner = menu;
    for (grid_index = 2; grid_index >= 0; grid_index--) {
        screen.box.panel.x = (grid_index * 40) + 56;
        create_menu_line_object(remove_race_track_menu_tile_on_close, &screen.box);
    }

    screen.box.panel.x = 18;
    screen.box.panel.width = 156;
    screen.box.panel.height = 1;
    screen.box.panel.blend_mode = BLEND_RATE_HALF;
    screen.box.panel.flags = MENU_LINE_SEMI_TRANS;
    screen.box.panel.color = COLOR_NEUTRAL;
    screen.box.state = 0;
    screen.box.owner = menu;
    for (grid_index = 2; grid_index >= 0; grid_index--) {
        screen.box.panel.y = (grid_index * 16) + 32;
        create_menu_line_object(remove_race_track_menu_tile_on_close, &screen.box);
    }

    screen.box.panel.x = 140;
    screen.box.panel.width = 32;
    screen.box.panel.height = 1;
    screen.box.panel.blend_mode = BLEND_RATE_HALF;
    screen.box.panel.flags = MENU_LINE_SEMI_TRANS;
    screen.box.panel.color = COLOR_BRIGHT_GRAY;
    screen.box.state = 0;
    screen.box.owner = menu;
    for (grid_index = 1; grid_index >= 0; grid_index--) {
        screen.box.panel.y = (grid_index * 16) + 40;
        create_menu_line_object(remove_race_track_menu_tile_on_close, &screen.box);
    }

    screen.box.panel.x -= 40;
    create_menu_line_object(remove_race_track_menu_tile_on_close, &screen.box);
    value_index = 0;
    for (grid_index = 0; grid_index < 3; grid_index++) {
        for (row_index = grid_index; row_index < 3; row_index++) {
            screen.label.x = (grid_index * 40) + 60;
            screen.label.y = (row_index * 16) + 36;
            screen.label.text = screen.payouts.buffers[value_index];
            value_index++;
            format_decimal_field_space_padded(keima_payout_factors[grid_index] *
                                                  race_betting_grid_row_factors[row_index],
                                              strlen(screen.label.text), screen.label.text);
            create_text_sprite_object(remove_race_track_menu_text_on_close, &screen.label);
        }
    }
}
