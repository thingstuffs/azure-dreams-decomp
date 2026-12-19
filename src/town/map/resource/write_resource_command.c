#include "common.h"
#include "engine/script.h"
#include "town/map/resource.h"

/* Pack a value in little-endian order and a code into the shared buffer and submit it. */
void write_resource_command(s32 value, s32 command) {
    town_resource_command[3] = value >> 8;
    town_resource_command[2] = value;
    town_resource_command[4] = value >> 0x10;
    town_resource_command[5] = value >> 0x18;
    town_resource_command[6] = command;
    call_script(town_resource_command);
}
