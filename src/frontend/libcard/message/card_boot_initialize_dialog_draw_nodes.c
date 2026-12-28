#include "common.h"
#include "shared/menu_display.h"
#include "frontend/libcard/message.h"

/* Gives each dialog draw node its own copy of the default display block and links all of them to one default vector. */
void card_boot_initialize_dialog_draw_nodes(CardMessageDialogBody *entity, s32 node_count)
{
    s32 i;
    s32 w0;
    s32 w1;
    s32 w2;
    s32 w3;

    for (i = 0; i < node_count; i++) {
        w0 = display_block_defaults.words[0];
        entity->entries[i] = &entity->nodes[i];
        entity->blocks[i].words[0] = w0;
        w1 = display_block_defaults.words[1];
        entity->blocks[i].words[1] = w1;
        w2 = display_block_defaults.words[2];
        entity->blocks[i].words[2] = w2;
        w3 = display_block_defaults.words[3];
        entity->nodes[i].block = &entity->blocks[i];
        entity->nodes[i].vector = &entity->vector;
        entity->blocks[i].words[3] = w3;
    }
    entity->vector.rotation_xy = display_vector_defaults.rotation_xy;
    entity->vector.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
    entity->vector.offset_yz = display_vector_defaults.offset_yz;
}
