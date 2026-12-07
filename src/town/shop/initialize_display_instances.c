#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"

/* Initialize and attach the display block and display position from the defaults, then apply their placement values. */
void initialize_display_instances(ItemMenuDisplayLinks *owner, ItemMenuDisplayBlock *block, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *template16 = &display_block_defaults;
    DisplayPositionWords *template12 = &display_vector_defaults;
    s32 *header_word;
    s32 *block_words = (s32 *)block;

    block_words[0] = template16->words[0];
    header_word = &template12->unk0;
    block_words[1] = template16->words[1];
    block_words[2] = template16->words[2];
    block_words[3] = template16->words[3];

    position->words.unk0 = *header_word;
    position->words.unk4 = template12->unk4;
    position->words.unk8 = template12->unk8;

    owner->display = block;
    owner->position = position;
    owner->unk_00 = 0;

    owner->display->x = -60;
    owner->display->y = -92;
    owner->display->depth = 0x200;
    owner->display->ramp = 0;
    owner->position->position.offset_y = 0x30;
    owner->display->mode = 4;
}
