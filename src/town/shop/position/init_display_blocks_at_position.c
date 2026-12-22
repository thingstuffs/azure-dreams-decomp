#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"

typedef struct {
    s32 value;
} S_800B4200_arg4;

/* Initialize the part's position block and display vector from their templates, link them to the part, then set
 * the position. The position block is written as the template's four words. */
void init_display_blocks_at_position(ItemMenuPart *part, ItemMenuPartPosition *position,
                   ItemMenuDisplayPosition *display_position, s32 x, S_800B4200_arg4 y_arg) {
    s32 y = y_arg.value;
    MenuDisplayBlock *params = (MenuDisplayBlock *)position;
    MenuDisplayBlock *params_template = &display_block_defaults;
    DisplayPositionWords *data_template = &display_vector_defaults;
    s32 *first_word;

    params->words[0] = params_template->words[0];
    first_word = &data_template->unk0;
    params->words[1] = params_template->words[1];
    params->words[2] = params_template->words[2];
    params->words[3] = params_template->words[3];

    display_position->words.unk0 = *first_word;
    display_position->words.unk4 = data_template->unk4;
    display_position->words.unk8 = data_template->unk8;


    part->position = position;
    part->vector = display_position;
    part->handler = 0;

    part->position->mode = 4;
    part->position->x = x + 0x80;
    part->position->y = y;
    part->position->depth = 0x200;
}
