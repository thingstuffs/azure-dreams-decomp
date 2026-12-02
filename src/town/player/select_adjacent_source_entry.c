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
    TownPlayerRecord *result;
    s32 selection;
    s32 offset;
    s32 initial_angle;
    SceneCollider *entry;
    SceneCollider *selected;

    result = destination;
    initial_angle = result->facing;
    selection = initial_angle + 0x100;
    if (selection >= 0) {
        selection >>= 7;
        offset = 0x800D0000;
    } else {
        selection = (initial_angle + 0x2FF) >> 7;
        offset = 0x800D0000;
    }

    /* The eight face IDs at 0x800D0484 use -1 for diagonal directions. */
    offset += 0x484;
    selection &= 0x1C;
    selection += offset;
    offset = *(s32 *)selection;
    if (offset != -1) {
        if (candidates->pending_flags[0] != 0) {
            selected = candidates->slots[0];
            candidates->head.selected = selected;
            candidates->selected_face = 0;
            entry = candidates->head.selected;
            offset = selected->mode;
            if ((offset == 1) || (offset == 3)) {
                result->carried_object = 0;
                selection = 0;
                return selection;
            }
            selection = 2;
            result->carried_object = entry;
            return selection;
        }

        if (candidates->pending_flags[offset] != 0) {
            selected = candidates->slots[offset];
            candidates->head.selected = selected;
            candidates->selected_face = offset;
            entry = candidates->head.selected;
            offset = entry->mode;
            if ((offset != 1) && (offset != 3)) {
                selection = 1;
                result->carried_object = entry;
                return selection;
            }
        }
    }
    result->carried_object = 0;
    selection = 0;
    return selection;
}
