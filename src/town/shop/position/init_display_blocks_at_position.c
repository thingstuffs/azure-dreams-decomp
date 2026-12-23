#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"

typedef struct {
    s32 value;
} S_800B4200_arg4;

/* Initialize the part's position block and display vector from their templates, link them to the part, then set
 * the position. The position block is written as the template's four words. */
void init_display_blocks_at_position(ItemMenuPart *part, StorageDisplayBlock *block,
                   ItemMenuDisplayPosition *display_position, s32 x, S_800B4200_arg4 y_arg) {
    s32 y = y_arg.value;
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 first_word;

    block->words[0] = display_defaults->words[0];
    block->words[1] = display_defaults->words[1];
    block->words[2] = display_defaults->words[2];
    first_word = vector_defaults->unk0;
    block->words[3] = display_defaults->words[3];

    display_position->words.unk0 = first_word;
    display_position->words.unk4 = vector_defaults->unk4;
    display_position->words.unk8 = vector_defaults->unk8;

    part->position = &block->display;
    part->vector = display_position;
    part->handler = 0;

    part->position->mode = 4;
    part->position->x = x + 0x80;
    part->position->y = y;
    part->position->depth = 0x200;
}
