#include "common.h"
#include "engine/script.h"
#include "town/map/resource.h"
#include "town/map/town_map_calls.h"

/* Calls the script of a text, then runs one more opcode: wait for a button, or park. */
void write_resource_command(u8 *text, s32 command) {
    s32 address = (s32)text; /* the script holds the address byte by byte, at an odd place */

    town_resource_command[3] = address >> 8;
    town_resource_command[2] = address;
    town_resource_command[4] = address >> 0x10;
    town_resource_command[5] = address >> 0x18;
    town_resource_command[6] = command;
    call_script(town_resource_command);
}
