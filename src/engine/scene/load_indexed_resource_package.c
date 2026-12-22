#include "engine/scene/scene_load.h"
#include "common.h"
#include "slus/data.h"

extern int file_load_com(void *arg);

/* Passes the indexed table pointer to file_load_com. */
int load_indexed_resource_package(short table_index)
{
    return file_load_com(indexed_resource_packages[table_index]);
}
