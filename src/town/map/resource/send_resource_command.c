#include "common.h"
#include "town/data.h"
#include "town/map/resource.h"
#include "town/map/town_map_calls.h"

/* Shows the text of one place of the town map; the script then stays parked. */
void write_town_map_resource_command(s32 entry_index) {
    write_resource_command(town_map_place_texts[entry_index], 0x23);
}
