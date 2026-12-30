#include "common.h"
#include "engine/scene.h"
#include "slus/data.h"

/* Initializes the two 64-entry tables to 1280 and 896. */
void reset_scene_sprite_history(void) {
    int entry_index;

    for (entry_index = 0x3F; entry_index >= 0; entry_index--) {
        scene_sprite_x_history[entry_index] = 1280;
        scene_sprite_y_history[entry_index] = 896;
    }
}
