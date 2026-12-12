#include "common.h"
#include "town/shop/floating_number_widget_g00612.h"

#include "town/shop/shop_window_layout_g00610.h"

/* Initialize and attach both town parts, then set the owner and part defaults. */
void initialize_shop_parts(ItemMenuDisplayLinks *owner, ItemMenuDisplayBlock *display, ItemMenuDisplayPosition *position) {
    s32 *defaults_a = display_block_defaults.words;
    DisplayPositionWords *defaults_b = &display_vector_defaults;
    s32 first_b_word;
    s32 *words = (s32 *)display;

    display->packed_color = display_block_defaults.words[0];
    words[1] = defaults_a[1];
    words[2] = defaults_a[2];
    first_b_word = display_vector_defaults.unk0;
    words[3] = defaults_a[3];
    position->words.unk0 = first_b_word;
    position->words.unk4 = defaults_b->unk4;
    position->words.unk8 = defaults_b->unk8;
    owner->display = display;
    owner->position = position;
    owner->unk_00 = 0;
    owner->display->x = 0;
    owner->display->y = -0x6C;
    owner->display->depth = 0x200;
    owner->display->mode = 4;
    owner->display->ramp = 0;
    owner->position->position.offset_y = 0x30;
}
