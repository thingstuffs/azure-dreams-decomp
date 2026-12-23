#include "common.h"
#include "shared/item_menu.h"
#include "shared/menu_display.h"

typedef struct {
    s32 value;
} StackArg;

/* Initialize the owner's instances from defaults and set their position. */
void initialize_positioned_display_templates(ItemMenuPart *owner, StorageDisplayBlock *display, ItemMenuDisplayPosition *vector,
                                            s32 x, StackArg y_arg, StackArg z_arg) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 first_word;
    s32 y = y_arg.value;
    s32 z = z_arg.value;

    display->words[0] = display_defaults->words[0];
    display->words[1] = display_defaults->words[1];
    display->words[2] = display_defaults->words[2];
    first_word = vector_defaults->unk0;
    display->words[3] = display_defaults->words[3];

    vector->words.unk0 = first_word;
    vector->words.unk4 = vector_defaults->unk4;
    vector->words.unk8 = vector_defaults->unk8;

    owner->position = &display->display;
    owner->vector = vector;
    owner->handler = 0;

    owner->position->x = x;
    owner->position->y = y;
    owner->position->depth = z;
    owner->position->mode = 4;
}
