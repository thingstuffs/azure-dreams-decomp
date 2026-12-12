#include "dungeon/menu/object_table_initialization_g00375.h"
#include "dungeon/menu/callback_position_updates_g00373.h"
#include "shared/item_menu.h"

/* Rotate the linked menu parts, reversing the second member of the pair. */
void set_object_value_and_negation(MenuTableSetup *object, s32 value) {
    s16 (*angles)[6];

    angles = (s16 (*)[6])object->vectors;
    angles[7][2] = value;
    angles[4][2] = value;
    angles[3][2] = value;
    angles[1][1] = value;
    ((ItemMenuDisplayPosition *)object->vectors)[2].position.rotation_y = (s16) (0 - value);
}
