#include "common.h"
#include "town/player.h"
#include "town/scene/collision.h"
#include "shared/direction.h"

/* With a valid facing side, try the overhead contact first (ADJACENT_OVERHEAD). Try the facing
 * contact (ADJACENT_PICKUP) only if there is no overhead contact. Both checks reject COLLIDER_SCRIPT
 * and COLLIDER_FACE_NO_CARRY. ADJACENT_NONE clears carried_object but can leave the rejected contact
 * in head.selected. */
s32 select_adjacent_source_entry(TownPlayerRecord *destination, MovingCollider *candidates) {
    s32 face;
    s32 mode;
    SceneCollider *entry;

    face = facing_collider_faces[((destination->facing + ANGLE_STEP / 2) / ANGLE_STEP) & DIRECTION_MASK];
    if (face != CONTACT_NO_FACE) {
        if (candidates->contact_counts[CONTACT_MIN_Z] != 0) {
            candidates->head.selected = candidates->slots[CONTACT_MIN_Z];
            candidates->selected_face = CONTACT_MIN_Z;
            entry = candidates->head.selected;
            mode = entry->mode;
            if (mode == COLLIDER_SCRIPT || mode == COLLIDER_FACE_NO_CARRY) {
                destination->carried_object = NULL;
                return ADJACENT_NONE;
            }
            destination->carried_object = entry;
            return ADJACENT_OVERHEAD;
        }
        if (candidates->contact_counts[face] != 0) {
            candidates->head.selected = candidates->slots[face];
            candidates->selected_face = face;
            entry = candidates->head.selected;
            mode = entry->mode;
            if (mode != COLLIDER_SCRIPT && mode != COLLIDER_FACE_NO_CARRY) {
                destination->carried_object = entry;
                return ADJACENT_PICKUP;
            }
        }
    }
    destination->carried_object = NULL;
    return ADJACENT_NONE;
}
