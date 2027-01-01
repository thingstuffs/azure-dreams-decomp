#include "common.h"
#include "shared/direction.h"
#include "dungeon/hud/display_setup.h"
#include "dungeon/hud/display_updates.h"
#include "dungeon/menu.h"

/* Layout of the dungeon menu: places it, and sets up and links its nine display nodes.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Places the first block of the menu: x -34, or -140 for the alternate place. */
void position_dungeon_menu_base_block(MenuTableSetup *setup, s32 alternate_position) {
    if (alternate_position != TOWER_HUD_ROTATION_SET) {
        setup->blocks->fields.x = -140;
    } else {
        setup->blocks->fields.x = -34;
    }
    setup->blocks->fields.y = -82;
    setup->blocks->fields.depth = 512;
}

#define DUNGEON_MENU_ELEMENT_COUNT 9

static void init_nine_entry_links(MenuTableSetup *setup, s32 alternate_layout);

/* Links the nine menu nodes to their blocks, vectors and record lists and sets their layout; the flag gives five
 * rotations a quarter turn (one of them the other way), else zero. */
static void init_nine_entry_links(MenuTableSetup *setup, s32 alternate_layout) {
    s32 entry_index;

    for (entry_index = 0; entry_index < DUNGEON_MENU_ELEMENT_COUNT; entry_index++) {
        setup->nodes[entry_index].block = &setup->blocks[entry_index];
    }

    for (entry_index = 0; entry_index < DUNGEON_MENU_ELEMENT_COUNT; entry_index++) {
        setup->nodes[entry_index].vector = &setup->vectors[entry_index];
    }

    for (entry_index = 0; entry_index < DUNGEON_MENU_ELEMENT_COUNT; entry_index++) {
        setup->nodes[entry_index].draw_commands = setup->record_lists[entry_index];
    }

    setup->vectors[1].position.offset_x = 95;
    setup->vectors[2].position.offset_x = 97;
    setup->vectors[5].position.offset_y = -15;
    setup->blocks[8].fields.x = 154;
    setup->blocks[8].fields.y = 105;
    setup->vectors[8].position.offset_y = -15;
    setup->vectors[8].position.rotation_x = ANGLE_HALF_TURN;

    if (alternate_layout != TOWER_HUD_ROTATION_SET) {
        return set_menu_part_rotations(setup, ANGLE_QUARTER_TURN);
    }
    set_menu_part_rotations(setup, 0);
}

/* Positions the dungeon menu, sets up nine nodes and links the indexed chain. Copies the menu's VRAM block and returns
 * the node from the chain builder.
 */
MenuDisplayNode *link_menu_nodes_and_copy_vram_block(MenuTableSetup *setup, s32 alternate_layout) {
    MenuDisplayNode *result;

    position_dungeon_menu_base_block(setup, alternate_layout);
    init_nine_entry_links(setup, alternate_layout);
    result = link_indexed_entry_chain(setup->nodes, alternate_layout);
    copy_menu_vram_block();
    return result;
}
