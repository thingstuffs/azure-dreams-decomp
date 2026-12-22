#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/object_node.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"

/*
 * Advances the encounter overlay's slide phases, moving its target in y, and clears the overlay's
 * object slot and flags the node for removal when the animation ends.
 */
void animate_encounter_overlay_slide(EncounterOverlayBody *transition, ObjectPosition *position,
                                     struct SpriteFrameState *unused_sprite) {
    u32 next_timer;

    switch ((s16)transition->phase) {
    case 0:
    default:
        return;

    case 1:
        position->z.w.i = 1;
        return;

    case 2:
        next_timer = 0x11;
        transition->slide_timer = next_timer; transition->phase++;
        return;

    case 3:
        position->y.w.i -= 8;
        transition->slide_timer--;
        if ((s16)transition->slide_timer > 0) {
            return;
        }
        transition->slide_timer = 0x11;
        transition->phase++;
        position->z.w.i = 3;
        return;

    case 4:
        position->y.w.i += 8;
        transition->slide_timer--;
        if ((s16)transition->slide_timer > 0) {
            return;
        }
        if (transition->variant == 0) {
            *encounter_object_slots = 0;
        } else {
            *encounter_overlay_object = 0;
        }
        NODE_MARK_REMOVE(transition);
        return;

    case 10:
        next_timer = 0x14;
        transition->slide_timer = next_timer; transition->phase++;
        return;

    case 11:
        position->y.w.i -= 8;
        transition->slide_timer--;
        if ((s16)transition->slide_timer > 0) {
            return;
        }
        if (transition->variant == 0) {
            *encounter_object_slots = 0;
        } else {
            *encounter_overlay_object = 0;
        }
        NODE_MARK_REMOVE(transition);
        return;
    }
}
