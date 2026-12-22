#include "dungeon/menu/object_table_initialization_g00375.h"
#include "dungeon/menu/callback_position_updates_g00373.h"

/* Rotate the linked menu parts, reversing the second member of the pair. */
void set_object_value_and_negation(MenuTableSetup *table, s32 rotation) {
    StorageVector *vectors = table->vectors;

    vectors[1].position.rotation_y = vectors[3].position.rotation_z =
        vectors[4].position.rotation_z = vectors[7].position.rotation_z = rotation;
    table->vectors[2].position.rotation_y = 0 - rotation;
}
