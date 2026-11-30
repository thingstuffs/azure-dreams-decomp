#include "common.h"
#include "m2c_compat.h"
#include "engine/scene.h"
#include "town/map/resource.h"


/* Pass D_800D1B64 to file_load_com. */
void load_resource_data(void) {
    file_load_com(D_800D1B64);
}
