#include "common.h"
#include "m2c_compat.h"
#include "engine/scene.h"
#include "town/map/resource.h"


/* Pass town_map_resource_load_descriptor to file_load_com. */
void load_resource_data(void) {
    file_load_com(town_map_resource_load_descriptor);
}
