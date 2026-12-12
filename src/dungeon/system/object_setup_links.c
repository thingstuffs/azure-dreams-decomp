/* Object setup links and its file-private helper. */
#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/menu/callback_position_updates_g00373.h"
#include "dungeon/menu/object_table_initialization_g00375.h"
#include "m2c_compat.h"
/* extern */
void set_attached_object_position(MenuTableSetup *setup, s32 alternate_position);
/* extern */
static void initialize_nine_entry_links(MenuTableSetup *setup, s32 enable_flag);

/* Links nine widget records to their data, vectors, and resources, then sets layout values and the
   enabled scale. */
static void initialize_nine_entry_links(MenuTableSetup *setup, s32 enable_flag) {
    s32 entry_index;
    s32 record_offset;

    for (entry_index = 0; entry_index < 9; entry_index++) {
        setup->nodes[entry_index].block = &setup->blocks[entry_index];
    }

    entry_index = 0;
    record_offset = entry_index;
    for (; entry_index < 9; entry_index++, record_offset += 0xC) {
        setup->nodes[entry_index].vector = (DisplayPositionWords *)((s8 *)setup->vectors + record_offset);
    }

    for (entry_index = 0; entry_index < 9; entry_index++) {
        setup->nodes[entry_index].draw_commands = setup->record_lists[entry_index];
    }

    *(s16 *)((s8 *)setup->vectors + 0x12) = 0x5F;
    *(s16 *)((s8 *)setup->vectors + 0x1E) = 0x61;
    *(s16 *)((s8 *)setup->vectors + 0x44) = -0xF;
    setup->blocks[8].fields.x = 0x9A;
    setup->blocks[8].fields.y = 0x69;
    *(s16 *)((s8 *)setup->vectors + 0x68) = -0xF;
    *(s16 *)((s8 *)setup->vectors + 0x60) = 0x800;

    if (enable_flag != 0) {
        return set_object_value_and_negation(setup, 0x400);
    }
    set_object_value_and_negation(setup, 0);
}

/*
 * Attaches the object position, initializes nine links, links the indexed chain, and runs shared
 * finalization; returns the chain-link result.
 */
s32 run_object_setup_and_finalize(MenuTableSetup *setup, s32 context) {
    s32 result;

    set_attached_object_position(setup, context);
    initialize_nine_entry_links(setup, context);
    result = link_indexed_entry_chain(*(s32 *)&setup->nodes, context);
    copy_menu_vram_block();
    return result;
}
