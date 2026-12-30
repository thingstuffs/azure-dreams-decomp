#include "common.h"
#include "shared/menu_display.h"
#include "frontend/libcard/message.h"

/* Gives each dialog draw node its own copy of the default display block and links all of them to one default vector. */
void card_boot_initialize_dialog_draw_nodes(CardMessageDialogBody *dialog, s32 node_count) {
    s32 i;
    s32 w0;
    s32 w1;
    s32 w2;
    s32 w3;

    for (i = 0; i < node_count; i++) {
        w0 = display_block_defaults.words[0];
        dialog->entries[i] = &dialog->nodes[i];
        dialog->blocks[i].words[0] = w0;
        w1 = display_block_defaults.words[1];
        dialog->blocks[i].words[1] = w1;
        w2 = display_block_defaults.words[2];
        dialog->blocks[i].words[2] = w2;
        w3 = display_block_defaults.words[3];
        dialog->nodes[i].block = &dialog->blocks[i];
        dialog->nodes[i].vector = &dialog->vector;
        dialog->blocks[i].words[3] = w3;
    }
    dialog->vector.rotation_xy = display_vector_defaults.rotation_xy;
    dialog->vector.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
    dialog->vector.offset_yz = display_vector_defaults.offset_yz;
}
