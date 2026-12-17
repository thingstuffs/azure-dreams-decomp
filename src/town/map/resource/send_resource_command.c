#include "common.h"
#include "town/data.h"
#include "town/map/resource.h"

/* Submit the indexed table value with code 0x23. */
void write_town_map_resource_command(s32 entry_index) {
    write_resource_command(town_map_resource_ids[entry_index], 0x23);
}
