#include "common.h"
#include "town/shop/floating_number_widget_g00612.h"

#include "town/shop/shop_window_layout_g00610.h"

/* Initialize and attach both town parts, then set the owner and part defaults. */
void initialize_shop_parts(ItemMenuDisplayLinks *owner, StorageDisplayBlock *display, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 first_word;

    display->words[0] = display_defaults->words[0];
    display->words[1] = display_defaults->words[1];
    display->words[2] = display_defaults->words[2];
    first_word = vector_defaults->unk0;
    display->words[3] = display_defaults->words[3];
    position->words.unk0 = first_word;
    position->words.unk4 = vector_defaults->unk4;
    position->words.unk8 = vector_defaults->unk8;
    owner->display = &display->display;
    owner->position = position;
    owner->unk_00 = 0;
    owner->display->x = 0;
    owner->display->y = -0x6C;
    owner->display->depth = 0x200;
    owner->display->mode = 4;
    owner->display->ramp = 0;
    owner->position->position.offset_y = 0x30;
}
