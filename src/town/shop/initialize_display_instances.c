#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"

/* Initialize and attach the display block and display position from the defaults, then apply their placement values. */
void initialize_display_instances(ItemMenuDisplayLinks *owner, StorageDisplayBlock *block, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 first_word;

    block->words[0] = display_defaults->words[0];
    block->words[1] = display_defaults->words[1];
    block->words[2] = display_defaults->words[2];
    first_word = vector_defaults->unk0;
    block->words[3] = display_defaults->words[3];

    position->words.unk0 = first_word;
    position->words.unk4 = vector_defaults->unk4;
    position->words.unk8 = vector_defaults->unk8;

    owner->display = &block->display;
    owner->position = position;
    owner->unk_00 = 0;

    owner->display->x = -60;
    owner->display->y = -92;
    owner->display->depth = 0x200;
    owner->display->ramp = 0;
    owner->position->position.offset_y = 0x30;
    owner->display->mode = 4;
}
