#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/object_node.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"

enum {
    BELDO_OVERLAY_IDLE = 0,
    BELDO_OVERLAY_SET_DEPTH = 1,
    BELDO_OVERLAY_START_ROUND_TRIP = 2,
    BELDO_OVERLAY_SLIDE_UP = 3,
    BELDO_OVERLAY_RETURN_AND_REMOVE = 4,
    BELDO_OVERLAY_BEGIN_EXIT = 10,
    BELDO_OVERLAY_SLIDE_UP_AND_REMOVE = 11
};

/*
 * Advances the encounter overlay's slide phases, moving its target in y, and clears the overlay's
 * object slot and flags the node for removal when the animation ends.
 */
void animate_encounter_overlay_slide(EncounterOverlayBody *transition, ObjectPosition *position,
                                     struct SpriteFrameState *unused_sprite) {
    u32 next_timer;

    switch (transition->phase) {
    case BELDO_OVERLAY_IDLE:
    default:
        return;

    case BELDO_OVERLAY_SET_DEPTH:
        position->z.w.i = 1;
        return;

    case BELDO_OVERLAY_START_ROUND_TRIP:
        next_timer = 17;
        transition->slide_timer = next_timer;
        transition->phase++;
        return;

    case BELDO_OVERLAY_SLIDE_UP:
        position->y.w.i -= 8;
        transition->slide_timer--;
        if (transition->slide_timer > 0) {
            return;
        }
        transition->slide_timer = 17;
        transition->phase++;
        position->z.w.i = 3;
        return;

    case BELDO_OVERLAY_RETURN_AND_REMOVE:
        position->y.w.i += 8;
        transition->slide_timer--;
        if (transition->slide_timer > 0) {
            return;
        }
        if (transition->variant == BELDO_OVERLAY_PRIMARY) {
            *encounter_object_slots = NULL;
        } else {
            *encounter_overlay_object = NULL;
        }
        NODE_MARK_REMOVE(transition);
        return;

    case BELDO_OVERLAY_BEGIN_EXIT:
        next_timer = 20;
        transition->slide_timer = next_timer;
        transition->phase++;
        return;

    case BELDO_OVERLAY_SLIDE_UP_AND_REMOVE:
        position->y.w.i -= 8;
        transition->slide_timer--;
        if (transition->slide_timer > 0) {
            return;
        }
        if (transition->variant == BELDO_OVERLAY_PRIMARY) {
            *encounter_object_slots = NULL;
        } else {
            *encounter_overlay_object = NULL;
        }
        NODE_MARK_REMOVE(transition);
        return;
    }
}
