#include "shared/menu_display.h"
#include "town/shop/storage_menu.h"

#include "town/person/entity_display_owner_g00624.h"

/* The renderer sees the links and their following chain as one MenuDisplayNode. */
void initialize_entity_display_parts(ItemMenuDisplayLinks *links, StorageDisplayBlock *part, ItemMenuDisplayPosition *vector) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 first_word;

    part->words[0] = display_defaults->words[0];
    part->words[1] = display_defaults->words[1];
    part->words[2] = display_defaults->words[2];
    first_word = vector_defaults->unk0;
    part->words[3] = display_defaults->words[3];

    vector->words.unk0 = first_word;
    vector->words.unk4 = vector_defaults->unk4;
    vector->words.unk8 = vector_defaults->unk8;

    links->display = &part->display;
    links->position = vector;
    links->unk_00 = 0;

    links->display->color.c.r = 0;
    links->display->color.c.g = 0;
    links->display->color.c.b = 0;
    links->display->x = 0;
    links->display->y = 0;
    links->display->depth = 0x200;
    links->display->ramp = 0x1000;
    links->position->position.offset_y = 0x30;
    links->display->mode = 4;
}
