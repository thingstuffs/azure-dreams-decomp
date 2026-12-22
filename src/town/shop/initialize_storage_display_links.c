#include "shared/menu_display.h"
#include "town/shop.h"
#include "shared/object_flags.h"
#include "engine/item.h"
#include "engine/node.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "slus.h"
#include "town.h"
#include "town/person.h"
#include "town/shop/object.h"
#include "town/shop/state.h"
#include "town/shop/floating_number_widget_g00612.h"

void initialize_storage_display_links(ItemMenuDisplayLinks *links, StorageDisplayBlock *primary, ItemMenuDisplayPosition *secondary) {
    s32 *defaults = display_block_defaults.words;
    DisplayPositionWords *vector = &display_vector_defaults;
    s32 head;
    s32 offset = -60;
    primary->words[0] = display_block_defaults.words[0];
    primary->words[1] = defaults[1];
    primary->words[2] = defaults[2];
    head = display_vector_defaults.unk0;
    primary->words[3] = defaults[3];
    secondary->words.unk0 = head;
    secondary->words.unk4 = vector->unk4;
    secondary->words.unk8 = vector->unk8;
    links->display = &primary->display;
    links->position = secondary;
    links->unk_00 = 0;
    links->display->x = offset;
    links->display->y = offset;
    links->display->depth = 0x228;
    links->display->ramp = 0;
    links->position->position.offset_y = 0x30;
    links->display->mode = 4;
}
