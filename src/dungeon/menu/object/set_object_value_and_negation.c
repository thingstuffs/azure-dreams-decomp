#include "dungeon/menu/object_table_initialization_g00375.h"
#include "dungeon/menu/callback_position_updates_g00373.h"

/* Rotate the linked menu parts, reversing the second member of the pair. */
void set_object_value_and_negation(MenuTableSetup *object, s32 value) {
    StorageVector *vectors = object->vectors;

    vectors[7].position.rotation_z = value;
    vectors[4].position.rotation_z = value;
    vectors[3].position.rotation_z = value;
    vectors[1].position.rotation_y = value;
    object->vectors[2].position.rotation_y = (s16) (0 - value);
}
