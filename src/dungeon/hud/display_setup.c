/* Create the dungeon HUD and set up its display nodes, blocks and vectors. */
/* Create the dungeon HUD and set up its display nodes, blocks and vectors. */
#include "dungeon/hud/display_setup.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/game_state.h"
#include "dungeon/menu.h"
#include "dungeon/menu_callbacks_api.h"
#include "engine/resource.h"

/* Initialize nine records and vectors from templates, setting each record's last byte to 4. */
void init_nine_records_and_vectors(MenuTableSetup *setup) {
    s32 i;

    for (i = 0; i < 9; i++) {
        setup->blocks[i].words[0] = display_block_defaults.words[0];
        setup->blocks[i].words[1] = display_block_defaults.words[1];
        setup->blocks[i].words[2] = display_block_defaults.words[2];
        setup->blocks[i].words[3] = display_block_defaults.words[3];
        setup->blocks[i].fields.order = MENU_DISPLAY_ORDER_DEFAULT;
        setup->vectors[i].words.rotation_xy = display_vector_defaults.rotation_xy;
        setup->vectors[i].words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        setup->vectors[i].words.offset_yz = display_vector_defaults.offset_yz;
    }
}

/* Point the menu setup at the dungeon menu's blocks, vectors, nodes and record lists, then fill the nine blocks and
 * vectors with defaults. Return 1. */
s32 init_nine_record_tables(MenuTableSetup *setup, MenuDisplayNode *nodes) {
    setup->blocks = dungeon_menu_element_blocks;
    setup->vectors = dungeon_menu_element_vectors;
    setup->nodes = nodes;
    setup->record_lists = &dungeon_menu_element_record_lists;
    init_nine_records_and_vectors(setup);
    return 1;
}

/* Create the dungeon menu object, showing the tower display style; return it, or 0 when an allocation fails. */
void *create_dungeon_menu_object(void) {
    MenuDisplayNode *nodes;
    DungeonMenuSetupBody *menu;
    MenuTableSetup *tables;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        dungeon_menu_object = object;
        nodes = alloc_node_body(0x100);
        menu = NODE_BODY(object);
        if (nodes != NULL) {
            tables = &menu->tables;
            init_nine_record_tables(tables, nodes);
            menu->cycle_index_ptr = &GAME_STATE->tower_display_style;
            /* The head display node sits in the node's sprite slot; draw_tinted_node_sprites reads it back as a node. */
            object->sprite = (SpriteFrameState *)link_menu_nodes_and_copy_vram_block(tables, *menu->cycle_index_ptr);
            invalidate_hud_cache(object);
            object->update_callback = update_dungeon_menu_object;
            register_node(object, draw_tinted_node_sprites_scratch);
            return object;
        }
        object->flags |= NODE_REMOVE;
        object = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return object;
}
