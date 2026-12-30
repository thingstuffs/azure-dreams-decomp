#include "common.h"

#include "shared/gpu_packets.h"
#include "engine/graphics.h"
#include "shared/menu_display.h"
#include "engine/effect.h"
#include "engine/menu/selection_menu.h"

/* Copy the display defaults into the gauge's block and vector. Clear draw commands and start the gauge closed at
 * (-108, -16) with draw order 4. */
void init_selection_menu_root_blocks(struct MenuSelectionBody *owner, MenuDisplayNode *gauge,
                                     MenuDisplayBlock *block, StorageVector *vector) {
    MenuDisplayBlock *primary_defaults = &display_block_defaults;
    DisplayPositionWords *secondary_defaults = &display_vector_defaults;
    s32 *default_rotation;

    block->words[0] = primary_defaults->words[0];
    default_rotation = &secondary_defaults->rotation_xy;
    block->words[1] = primary_defaults->words[1];
    block->words[2] = primary_defaults->words[2];
    block->words[3] = primary_defaults->words[3];

    vector->words.rotation_xy = *default_rotation;
    vector->words.rotation_z_offset_x = secondary_defaults->rotation_z_offset_x;
    vector->words.offset_yz = secondary_defaults->offset_yz;

    gauge->block = block;
    gauge->vector = vector;
    gauge->draw_commands = NULL;

    gauge->block->fields.x = -108;
    gauge->block->fields.y = -16;
    gauge->block->fields.order = MENU_DISPLAY_ORDER_DEFAULT;
    set_selection_menu_opening_ratio(gauge, 0, 1);
}
