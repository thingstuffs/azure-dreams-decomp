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
void baken_uriba(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    Screen screen;
    ObjectNodeHeader *allocation;
    KeimaSelectionMenu *menu;
    s32 grid_index;
    s32 row_index;
    s32 value_index;

    menu = 0;
    screen.headings = race_track_runner_header_labels;
    screen.payouts = race_track_payout_cell_text_buffers;
    allocation = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (allocation != 0) {
        menu = NODE_BODY(allocation);
        allocation->update_callback = update_race_track_selection_menu;
    }

    screen.label.x = 0x14;
    screen.label.y = 0x14;
    screen.label.blend_mode = BLEND_RATE_ADD_QUARTER;
    screen.label.clut = CLUT_ID(0, 498);
    screen.label.flags = 0;
    screen.label.color = COLOR_NEUTRAL;
    screen.label.text = race_track_payout_grid_heading_message;
    screen.label.state = 0;
    screen.label.owner = menu;
    func_800201C8(retire_text_when_linked_removed, &screen.label);

    grid_index = 2;
    while (grid_index >= 0) {
        screen.label.x = (grid_index * 0x28) + 0x48;
        screen.label.text = screen.headings.labels[grid_index];
        func_800201C8(retire_text_when_linked_removed, &screen.label);
        grid_index--;
    }

    screen.label.x = 0x20;
    for (grid_index = 2; grid_index >= 0; grid_index--) {
        screen.label.y = (grid_index * 0x10) + 0x24;
        screen.label.text = screen.headings.labels[grid_index + 1];
        func_800201C8(retire_text_when_linked_removed, &screen.label);
    }

    screen.box.panel.x = 0x10;
    screen.box.panel.y = 0x10;
    screen.box.panel.width = 0xA0;
    screen.box.panel.height = 0x40;
    screen.box.panel.blend_mode = BLEND_RATE_SUBTRACT;
    screen.box.panel.flags = MENU_LINE_SEMI_TRANS;
    screen.box.panel.color = 0x00606060;
    screen.box.state = 0;
    screen.box.owner = menu;
    func_8002025C(fade_linked_object_color, &screen.box);

    screen.box.panel.y = 0x12;
    screen.box.panel.width = 1;
    screen.box.panel.height = 0x3C;
    screen.box.panel.blend_mode = BLEND_RATE_HALF;
    screen.box.panel.flags = MENU_LINE_SEMI_TRANS;
    screen.box.panel.color = COLOR_NEUTRAL;
    screen.box.state = 0;
    screen.box.owner = menu;
    for (grid_index = 2; grid_index >= 0; grid_index--) {
        screen.box.panel.x = (grid_index * 0x28) + 0x38;
        func_8002025C(retire_tile_when_linked_removed, &screen.box);
    }

    screen.box.panel.x = 0x12;
    screen.box.panel.width = 0x9C;
    screen.box.panel.height = 1;
    screen.box.panel.blend_mode = BLEND_RATE_HALF;
    screen.box.panel.flags = MENU_LINE_SEMI_TRANS;
    screen.box.panel.color = COLOR_NEUTRAL;
    screen.box.state = 0;
    screen.box.owner = menu;
    for (grid_index = 2; grid_index >= 0; grid_index--) {
        screen.box.panel.y = (grid_index * 0x10) + 0x20;
        func_8002025C(retire_tile_when_linked_removed, &screen.box);
    }

    screen.box.panel.x = 0x8C;
    screen.box.panel.width = 0x20;
    screen.box.panel.height = 1;
    screen.box.panel.blend_mode = BLEND_RATE_HALF;
    screen.box.panel.flags = MENU_LINE_SEMI_TRANS;
    screen.box.panel.color = 0x00C0C0C0;
    screen.box.state = 0;
    screen.box.owner = menu;
    for (grid_index = 1; grid_index >= 0; grid_index--) {
        screen.box.panel.y = (grid_index * 0x10) + 0x28;
        func_8002025C(retire_tile_when_linked_removed, &screen.box);
    }

    screen.box.panel.x -= 0x28;
    func_8002025C(retire_tile_when_linked_removed, &screen.box);
    value_index = 0;
    for (grid_index = 0; grid_index < 3; grid_index++) {
        for (row_index = grid_index; row_index < 3; row_index++) {
            screen.label.x = (grid_index * 0x28) + 0x3C;
            screen.label.y = (row_index * 0x10) + 0x24;
            screen.label.text = screen.payouts.buffers[value_index];
            value_index++;
            format_decimal_field_space_padded(keima_payout_factors[grid_index] *
                          race_betting_grid_row_factors[row_index],
                          strlen(screen.label.text), screen.label.text);
            func_800201C8(retire_text_when_linked_removed, &screen.label);
        }
    }
}
