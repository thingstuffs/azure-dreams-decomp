#include "dungeon/hud/display_setup.h"
#include "dungeon/hud/display_updates.h"

/* Rotate the linked menu parts, reversing the second member of the pair. */
void set_menu_part_rotations(MenuTableSetup *table, s32 rotation) {
    StorageVector *vectors = table->vectors;

    vectors[1].position.rotation_y = vectors[3].position.rotation_z =
        vectors[4].position.rotation_z = vectors[7].position.rotation_z = rotation;
    table->vectors[2].position.rotation_y = 0 - rotation;
}
