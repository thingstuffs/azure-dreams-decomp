/* Sets up and links the nine display nodes of the dungeon menu. */
#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/menu/callback_position_updates_g00373.h"
#include "dungeon/menu/object_table_initialization_g00375.h"
#include "shared/direction.h"

enum { DUNGEON_MENU_ELEMENT_COUNT = 9 };


static void initialize_nine_entry_links(MenuTableSetup *setup, s32 alternate_layout);

/* Links the nine menu nodes to their blocks, vectors and record lists and sets their layout; the flag gives five
 * rotations a quarter turn (one of them the other way), else zero. */
static void initialize_nine_entry_links(MenuTableSetup *setup, s32 alternate_layout) {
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

    setup->vectors[1].position.offset_x = 0x5F;
    setup->vectors[2].position.offset_x = 0x61;
    setup->vectors[5].position.offset_y = -0xF;
    setup->blocks[8].fields.x = 0x9A;
    setup->blocks[8].fields.y = 0x69;
    setup->vectors[8].position.offset_y = -0xF;
    setup->vectors[8].position.rotation_x = ANGLE_HALF_TURN;

    if (alternate_layout != 0) {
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
    initialize_nine_entry_links(setup, alternate_layout);
    result = link_indexed_entry_chain(setup->nodes, alternate_layout);
    copy_menu_vram_block();
    return result;
}
