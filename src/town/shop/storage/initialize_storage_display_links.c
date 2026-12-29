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

void initialize_storage_display_links(ItemMenuDisplayLinks *links, MenuDisplayBlock *display, ItemMenuDisplayPosition *position) {
    s32 *defaults = display_block_defaults.words;
    DisplayPositionWords *vector = &display_vector_defaults;
    s32 rotation_xy;
    s32 offset = -60;
    display->words[0] = display_block_defaults.words[0];
    display->words[1] = defaults[1];
    display->words[2] = defaults[2];
    rotation_xy = display_vector_defaults.rotation_xy;
    display->words[3] = defaults[3];
    position->words.rotation_xy = rotation_xy;
    position->words.rotation_z_offset_x = vector->rotation_z_offset_x;
    position->words.offset_yz = vector->offset_yz;
    links->display = &display->fields;
    links->position = position;
    links->draw_commands = 0;
    links->display->x = offset;
    links->display->y = offset;
    links->display->depth = 0x228;
    links->display->scale_y = 0;
    links->position->position.offset_y = 0x30;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}
