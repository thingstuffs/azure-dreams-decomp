#include "common.h"
#include "town/player.h"
#include "town/scene/collision.h"


/*
 * Uses the angle table to select the source or an available alternate slot, rejecting entry types
 * one and three. Stores the selected pointer and returns two for the source, one for an alternate,
 * or zero with a cleared pointer.
 */
s32 select_adjacent_source_entry(TownPlayerRecord *destination, MovingCollider *candidates)
{
    s32 face;
    s32 mode;
    SceneCollider *entry;

    face = D_800D0484[((destination->facing + 0x100) / 512) & 7];
    if (face != -1) {
        if (candidates->pending_flags[0] != 0) {
            candidates->head.selected = candidates->slots[0];
            candidates->selected_face = 0;
            entry = candidates->head.selected;
            mode = entry->mode;
            if (mode == 1 || mode == 3) {
                destination->carried_object = 0;
                return 0;
            }
            destination->carried_object = entry;
            return 2;
        }
        if (candidates->pending_flags[face] != 0) {
            candidates->head.selected = candidates->slots[face];
            candidates->selected_face = face;
            entry = candidates->head.selected;
            mode = entry->mode;
            if (mode != 1 && mode != 3) {
                destination->carried_object = entry;
                return 1;
            }
        }
    }
    destination->carried_object = 0;
    return 0;
}
