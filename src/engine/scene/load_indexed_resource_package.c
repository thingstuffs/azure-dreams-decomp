#include "engine/scene/scene_load.h"
#include "common.h"
#include "slus/data.h"
#include "engine/scene.h"


/* Passes the indexed table pointer to file_load_com. */
void load_indexed_resource_package(short table_index)
{
    file_load_com(indexed_resource_packages[table_index]);
}
