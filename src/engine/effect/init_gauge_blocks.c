#include "common.h"

#include "shared/gpu_packets.h"
#include "engine/graphics.h"
#include "shared/menu_display.h"
#include "engine/effect.h"
#include "engine/menu/selection_menu.h"

/* Initialize the object and its two data blocks from defaults, then apply starting settings. */
void init_selection_menu_root_blocks(struct MenuSelectionBody *owner, MenuDisplayNode *gauge,
                       MenuDisplayBlock *primary_data, StorageVector *secondary_data) {
    MenuDisplayBlock *primary_defaults = &display_block_defaults;
    DisplayPositionWords *secondary_defaults = &display_vector_defaults;
    s32 *secondary_first;

    primary_data->words[0] = primary_defaults->words[0];
    secondary_first = &secondary_defaults->rotation_xy;
    primary_data->words[1] = primary_defaults->words[1];
    primary_data->words[2] = primary_defaults->words[2];
    primary_data->words[3] = primary_defaults->words[3];

    secondary_data->words.rotation_xy = *secondary_first;
    secondary_data->words.rotation_z_offset_x = secondary_defaults->rotation_z_offset_x;
    secondary_data->words.offset_yz = secondary_defaults->offset_yz;

    gauge->block = primary_data;
    gauge->vector = secondary_data;
    gauge->draw_commands = 0;

    gauge->block->fields.x = -0x6C;
    gauge->block->fields.y = -0x10;
    gauge->block->fields.order = 4;
    set_selection_menu_opening_ratio(gauge, 0, 1);
}
