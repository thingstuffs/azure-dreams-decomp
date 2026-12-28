/* Object setup links and its file-private helper. */
#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/menu/callback_position_updates_g00373.h"
#include "dungeon/menu/object_table_initialization_g00375.h"
#include "shared/direction.h"


static void initialize_nine_entry_links(MenuTableSetup *setup, s32 enable_flag);

/* Links the nine menu nodes to their blocks, vectors and record lists and sets their layout; the flag gives five
 * rotations a quarter turn (one of them the other way), else zero. */
static void initialize_nine_entry_links(MenuTableSetup *setup, s32 enable_flag) {
    s32 entry_index;

    for (entry_index = 0; entry_index < 9; entry_index++) {
        setup->nodes[entry_index].block = &setup->blocks[entry_index];
    }

    for (entry_index = 0; entry_index < 9; entry_index++) {
        setup->nodes[entry_index].vector = &setup->vectors[entry_index];
    }

    for (entry_index = 0; entry_index < 9; entry_index++) {
        setup->nodes[entry_index].draw_commands = setup->record_lists[entry_index];
    }

    setup->vectors[1].position.offset_x = 0x5F;
    setup->vectors[2].position.offset_x = 0x61;
    setup->vectors[5].position.offset_y = -0xF;
    setup->blocks[8].fields.x = 0x9A;
    setup->blocks[8].fields.y = 0x69;
    setup->vectors[8].position.offset_y = -0xF;
    setup->vectors[8].position.rotation_x = ANGLE_HALF_TURN;

    if (enable_flag != 0) {
        return set_menu_part_rotations(setup, 0x400);
    }
    set_menu_part_rotations(setup, 0);
}

/*
 * Attaches the object position, initializes nine links, links the indexed chain, and runs shared
 * finalization; returns the chain-link result.
 */
MenuDisplayNode *link_menu_nodes_and_copy_vram_block(MenuTableSetup *setup, s32 context) {
    MenuDisplayNode *result;

    position_dungeon_menu_base_block(setup, context);
    initialize_nine_entry_links(setup, context);
    result = link_indexed_entry_chain(setup->nodes, context);
    copy_menu_vram_block();
    return result;
}
