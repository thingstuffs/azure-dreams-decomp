#include "common.h"
#include "engine/menu.h"

/* Initialize seven slots with coordinate pairs and pointers to embedded buffers. */
void layout_menu_backdrop_display_entries(SevenEntryMenuBackdropBody *host)
{
    SevenEntryMenuBackdropNode *slot;
    void *shared_buffer;
    s16 right_x;
    s16 bottom_y;

    slot = host->node_pointers[0];
    slot->display_block->fields.x = 6;
    slot->display_block->fields.y = 0x10;
    slot->buffer = host->ellipse_commands;

    slot = host->node_pointers[5];
    slot->display_block->fields.x = 0;
    slot->display_block->fields.y = 0;
    slot->buffer = host->upper_commands;

    slot = host->node_pointers[6];
    slot->display_block->fields.x = 0x68;
    slot->display_block->fields.y = 0;
    slot->buffer = host->lower_commands;

    slot = host->node_pointers[1];
    right_x = 0xA0;
    bottom_y = 0x70;
    slot->display_block->fields.x = right_x;
    shared_buffer = host->tile_page_commands;
    slot->display_block->fields.y = bottom_y;
    slot->buffer = shared_buffer;

    slot = host->node_pointers[2];
    slot->display_block->fields.x = 0;
    slot->display_block->fields.y = bottom_y;
    slot->buffer = shared_buffer;

    slot = host->node_pointers[3];
    slot->display_block->fields.x = right_x;
    slot->display_block->fields.y = 0;
    slot->buffer = shared_buffer;

    slot = host->node_pointers[4];
    slot->display_block->fields.x = 0;
    slot->display_block->fields.y = 0;
    slot->buffer = shared_buffer;
}
