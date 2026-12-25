#include "common.h"
#include "shared/menu_display.h"
#include "engine/menu.h"

/* Initializes menu backdrop nodes, their pointer table and shared position from the display defaults. */
void initialize_menu_backdrop_display_nodes(SevenEntryMenuBackdropBody *body, s32 node_count)
{
    s32 i;
    s32 w0;

    for (i = 0; i < node_count; i++) {
        w0 = display_block_defaults.words[0];
        body->node_pointers[i] = &body->nodes[i];
        body->blocks[i].words[0] = w0;
        body->blocks[i].words[1] = display_block_defaults.words[1];
        body->blocks[i].words[2] = display_block_defaults.words[2];
        body->blocks[i].words[3] = display_block_defaults.words[3];
        body->nodes[i].block = &body->blocks[i];
        body->nodes[i].vector = &body->display_position.words;
    }
    body->display_position.words.rotation_xy = display_vector_defaults.rotation_xy;
    body->display_position.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
    body->display_position.words.offset_yz = display_vector_defaults.offset_yz;
}
