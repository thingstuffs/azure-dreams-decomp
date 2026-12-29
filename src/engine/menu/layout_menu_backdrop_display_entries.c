#include "common.h"
#include "engine/menu.h"

/* Initialize seven slots with coordinate pairs and pointers to embedded buffers. */
void layout_menu_backdrop_display_entries(SevenEntryMenuBackdropBody *host)
{
    AnimatedPanelLink *slot;
    void *shared_buffer;
    s16 right_x;
    s16 bottom_y;

    slot = host->node_pointers[BACKDROP_ELLIPSE];
    slot->block->fields.x = 6;
    slot->block->fields.y = 0x10;
    slot->draw_commands = host->ellipse_glow;

    slot = host->node_pointers[BACKDROP_LEFT_GLOW];
    slot->block->fields.x = 0;
    slot->block->fields.y = 0;
    slot->draw_commands = host->left_glow;

    slot = host->node_pointers[BACKDROP_RIGHT_GLOW];
    slot->block->fields.x = 0x68;
    slot->block->fields.y = 0;
    slot->draw_commands = host->right_glow;

    slot = host->node_pointers[BACKDROP_BOTTOM_RIGHT];
    right_x = 0xA0;
    bottom_y = 0x70;
    slot->block->fields.x = right_x;
    shared_buffer = host->tile_page_commands;
    slot->block->fields.y = bottom_y;
    slot->draw_commands = shared_buffer;

    slot = host->node_pointers[BACKDROP_BOTTOM_LEFT];
    slot->block->fields.x = 0;
    slot->block->fields.y = bottom_y;
    slot->draw_commands = shared_buffer;

    slot = host->node_pointers[BACKDROP_TOP_RIGHT];
    slot->block->fields.x = right_x;
    slot->block->fields.y = 0;
    slot->draw_commands = shared_buffer;

    slot = host->node_pointers[BACKDROP_TOP_LEFT];
    slot->block->fields.x = 0;
    slot->block->fields.y = 0;
    slot->draw_commands = shared_buffer;
}
