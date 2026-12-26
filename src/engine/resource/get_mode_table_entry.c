#include "common.h"
#include "slus/runtime_directory.h"

#include "engine/resource.h"
#include "slus/data.h"


/* Returns a creature's default name from the table the current mode selects. */
char *get_mode_table_entry(s32 index)
{
    if (runtime_dispatch_mode_alias[0] == SCENE_CATEGORY_DUNGEON) {
        return runtime_mode_two_values[index];
    }

    return creature_default_name_pointers[index];
}
