#include "town/scene/map_entry_responses.h"
#include "town/scene/record_actions.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/coordinates.h"
#include "town/scene.h"
#include "town/player.h"





/* If the map that the player came from has an enabled entry, calls mia_storker_set with the entry's variant, at the
 * entry's offset from the scene anchor. */
void spawn_mia_storker_for_slot(s32 previous_map_index)
{
    s16 position[2];
    u8 entry_index;
    u8 *entry;
    u8 variant;
    s32 x;
    s32 y;

    entry_index = scene_callback_entry_indices[previous_map_index];
    if (entry_index != 0x1C) {
        u8 *entries = scene_callback_coordinate_entries;
        entry = &entries[entry_index * 3];
        if (entry[2] != 0) {
            copy_scene_payload_position(position);
            variant = entry[1];
            x = (entry[0] << 6) + position[0] + 0x20;
            y = position[1] - 0x40;
            town_scene_root->services->mia_storker_set(
                0xF,
                variant,
                x,
                y);
        }
    }
}
