#include "dungeon/menu/object_table_initialization_g00375.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/menu.h"
#include "dungeon/menu_callbacks_api.h"
#include "engine/resource.h"

/* Initialize nine records and vectors from templates, setting each record's last byte to 4. */
void initialize_nine_records_and_vectors(MenuTableSetup *setup) {
    s32 i;

    for (i = 0; i < 9; i++) {
        /* BYTES: keep the packed field copies before setting the block mode. */
        setup->blocks[i].fields.unk_00 = display_block_defaults.fields.unk_00;
        __builtin_memcpy(&setup->blocks[i].fields.scale_x, &display_block_defaults.fields.scale_x, sizeof(s32));
        __builtin_memcpy(&setup->blocks[i].fields.x, &display_block_defaults.fields.x, sizeof(s32));
        __builtin_memcpy(&setup->blocks[i].fields.depth, &display_block_defaults.fields.depth, sizeof(s32));
        setup->blocks[i].fields.mode = 4;
        setup->vectors[i].words.unk0 = display_vector_defaults.unk0;
        setup->vectors[i].words.unk4 = display_vector_defaults.unk4;
        setup->vectors[i].words.unk8 = display_vector_defaults.unk8;
    }
}

/* Assign the object tables and mode, then initialize the object. */
s32 initialize_nine_record_tables(MenuTableSetup *setup, MenuDisplayNode *nodes) {
    setup->blocks = dungeon_menu_element_blocks;
    setup->vectors = dungeon_menu_element_vectors;
    setup->nodes = nodes;
    setup->record_lists = &dungeon_menu_element_record_lists;
    initialize_nine_records_and_vectors(setup);
    return 1;
}

/* Allocate and initialize an object, marking allocation failure in the status flags. */
void *create_dungeon_menu_object(void) {
    MenuDisplayNode *nodes;
    register DungeonMenuSetupBody *header;
    s32 *source_table;
    MenuTableSetup *data;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        dungeon_menu_object = object;
        nodes = allocate_node_body(0x100);
        header = NODE_BODY(object);
        if (nodes != 0) {
            data = &header->tables;
            initialize_nine_record_tables(data, nodes);
            source_table = (s32 *)0x800133A0;
            header->cycle_index_ptr = source_table;
            /* The head display node sits in the node's sprite slot; draw_tinted_node_sprites reads it back as a node. */
            object->sprite = (SpriteFrameState *)run_object_setup_and_finalize(data, source_table[0]);
            invalidate_hud_cache(object);
            object->update_callback = update_dungeon_menu_object;
            register_node(object, dungeon_menu_tag);
            return object;
        }
        object->flags |= NODE_REMOVE;
        object = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return object;
}
