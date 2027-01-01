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
#include "town/menu/common/money_panel.h"

/* Start the storage list at zero height. The opening animation increases the vertical scale of the whole list. */
void init_storage_display_links(ItemMenuDisplayLinks *links, MenuDisplayBlock *display,
                                ItemMenuDisplayPosition *position) {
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
    links->draw_commands = NULL;
    links->display->x = offset;
    links->display->y = offset;
    links->display->depth = 552;
    links->display->scale_y = 0;
    links->position->position.offset_y = 48;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}
