#include "common.h"
#include "engine/script/opcodes.h"
#include "town/scene/image_data.h"
#include "town/scene/image_links.h"
#include "town/scene/house_29/apply_selected_scene_entry.h"

/* The data of room 0x1D of area 0xB. Its door leads back to the same room of the area; the other four objects stand in
 * the room. The first object set names the entries, the second the choice. */
const RoomSceneData D_800173A4 = {
    { 0x8A8, 0x8A9 },
    0,
    { { 0 } },
    { { 0xB, 0, D_800173A4.exit_response } },
    { { D_800160F8, apply_selected_scene_entry, D_800173A4.choice_entries } },
    {
        { 0x1D800000, 0, 0, 0, { .spawn_entries = D_800173A4.spawn_entries } },
        /* The load end is 12 bytes past the base. The empty choice list skips the header size calculation. */
        { 0x1D800000, 0, &D_800173A4.cd_header, D_800173A4.cd_header_offset_base + 0xC,
          { .rows = D_800173A4.choices }, D_800173A4.flag_dependencies, 0x8AA, 1 },
        { 0 },
    },
    { 0xB, 0x1D, 0x180, 0x320, &D_800173A4.exit_scene_file, 0, 1 },
    { 0, 0x18D4 },
    { 0, 0x80 },
    0,
    { SCRIPT_OP_END_MESSAGE },
    { 0, 0x80 },
    { SCRIPT_OP_END_MESSAGE, 1, 0, 0, 0xEA, 3 },
    { 0 },
    { 0x09816000, 0x115C },
    0,
    0,
    0,
    0x8C42,
    { { 0 } },
    { { 0 } },
    0,
    { 0 },
    7,
    {
        { 0, 0x40, 1, 1, 0, 0, 0, { .map_change = &D_800173A4.exit_map_change }, { 0x50 }, 0x1E0, 0x240 },
        { 0, 0x40, 1, 0, 0xFF, 0, 0, { 0 }, { 0xA4 }, 0x260, 0x160 },
        { 0, 0x40, 1, 0, 0xFF, 0, 0, { 0 }, { 0x53 }, 0x360, 0x60 },
        { 0, 0x40, 1, 0, 0xFF, 0, 0, { 0 }, { 0x55 }, 0x1E0, 0x60 },
        { 0, 0x40, 1, 0, 0xFF, 0, 0, { 0 }, { 0x5A }, 0x220, 0x60 },
        { 0, 0x80 },
    },
    { { 0, 0x80 }, { 0, 0x80 } },
};
