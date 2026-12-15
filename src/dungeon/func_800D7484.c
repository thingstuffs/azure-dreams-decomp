#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "dungeon.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Run both setup calls, compute the result from the pointed value, and finalize. */
MenuDisplayNode *run_object_setup_and_finalize(MenuTableSetup *setup, s32 context) {
    MenuDisplayNode *result;

    set_attached_object_position(setup, context);
    initialize_nine_entry_links(setup, context);
    result = link_indexed_entry_chain(setup->nodes, context);
    copy_menu_vram_block();
    return result;
}
