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
    first_word = vector_defaults->rotation_xy;
    display->words[3] = display_defaults->words[3];

    vector->words.rotation_xy = first_word;
    vector->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    vector->words.offset_yz = vector_defaults->offset_yz;

    owner->position = &display->display;
    owner->vector = vector;
    owner->handler = 0;

    owner->position->x = x;
    owner->position->y = y;
    owner->position->depth = z;
    owner->position->order = 4;
}
