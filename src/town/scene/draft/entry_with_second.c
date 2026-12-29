#include "common.h"
#include "engine/script/opcodes.h"
#include "town/scene/image_data.h"
#include "town/scene/image_links.h"

/* The data of the small scene 22: the exit door and one object. The door leads to map 0x16 of area 0xB. */
const SmallScene22Data D_80016CC0 = {
    { { 0, 0x80 }, 0, { SCRIPT_OP_END_MESSAGE }, { 0, 0x80 }, { SCRIPT_OP_END_MESSAGE, 1, 0, 0, 0xF0, 3 }, { 0 }, { 0x16000, vivian_scene_dev_asset_path } },
    0,
    { 0 },
    { 0 },
    {
        { 0, 0x40, 1, 1, 0, 0, 0, { .map_change = &vivian_scene_exit_map_change_input }, { 0x50 }, 0xE0, 0x1A0 },
        { 0, 0x40, 1, 1, 0, 0, 0, { 0 }, { 0x09 }, 0x180, 0x120 },
        { 0, 0x80 },
    },
};
