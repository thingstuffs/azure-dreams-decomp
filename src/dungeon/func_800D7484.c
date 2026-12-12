#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "dungeon.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

void set_attached_object_position(MenuTableSetup *setup, s32 alternate_position);

/* Run both setup calls, compute the result from the pointed value, and finalize. */
s32 run_object_setup_and_finalize(MenuTableSetup *setup, s32 context) {
    s32 result;

    set_attached_object_position(setup, context);
    initialize_nine_entry_links(setup, context);
    result = link_indexed_entry_chain(*(s32 *)&setup->nodes, context);
    copy_menu_vram_block();
    return result;
}
