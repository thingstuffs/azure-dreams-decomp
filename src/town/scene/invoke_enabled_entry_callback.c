#include "town/scene/map_entry_responses.h"
#include "town/scene/record_actions.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/coordinates.h"
#include "town/scene.h"
#include "town/player.h"





/* Invokes the town callback for an enabled entry using its mode and adjusted position. */
void invoke_enabled_entry_callback(s32 slot_id)
{
    s16 position[2];
    u8 entry_index;
    u8 *entry;
    u8 mode;
    s32 x;
    s32 y;

    0 >> 0;
    entry_index = scene_callback_entry_indices[slot_id];
    if (entry_index != 0x1C) {
        u8 *entries = scene_callback_coordinate_entries;
        entry = &entries[entry_index * 3];
        if (entry[2] != 0) {
            copy_scene_payload_position(position);
            mode = entry[1];
            x = (entry[0] << 6) + position[0] + 0x20;
            y = position[1] - 0x40;
            town_scene_root->services->callback_264(
                0xF,
                mode,
                x,
                y);
        }
    }
}
