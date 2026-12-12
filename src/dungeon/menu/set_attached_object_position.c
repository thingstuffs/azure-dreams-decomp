#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "dungeon/menu/object_table_initialization_g00375.h"


/* Set the attached object position according to the alternate-position flag. */
void set_attached_object_position(MenuTableSetup *setup, s32 alternate_position) {
    if (alternate_position != 0) {
        setup->blocks->fields.x = -0x8C;
    } else {
        setup->blocks->fields.x = -0x22;
    }
    setup->blocks->fields.y = -0x52;
    setup->blocks->fields.depth = 0x200;
}
