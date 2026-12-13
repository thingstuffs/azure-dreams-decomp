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
void animate_encounter_overlay_slide(EncounterOverlayBody *transition_arg, ObjectPosition *target)
{
    EncounterOverlayBody *transition = transition_arg;
    s32 state;
    u16 timer;
    u32 next_state;
    u32 next_timer;
    DungeonObjectFlagPage *page;

    state = (s16)transition->phase;
    switch (state) {
    case 0:
    default:
        return;

    case 1:
        target->z.w.i = 1;
        return;

    case 2:
        next_state = transition->phase;
        next_timer = 0x11;
        transition->slide_timer = next_timer;
        transition->phase = next_state + 1;
        return;

    case 3:
        target->y.w.i = target->y.w.i - 8;
        timer = transition->slide_timer - 1;
        transition->slide_timer = timer;
        if ((timer << 16) > 0) {
            return;
        }
        transition->slide_timer = 0x11;
        transition->phase = transition->phase + 1;
        target->z.w.i = 3;
        return;

    case 4:
        target->y.w.i = target->y.w.i + 8;
        timer = transition->slide_timer - 1;
        transition->slide_timer = timer;
        if ((timer << 16) > 0) {
            return;
        }
        if (transition->variant == 0) {
            *encounter_object_slots = 0;
        } else {
            *encounter_overlay_object = 0;
        }
        NODE_HEADER(transition)->flags |= 0x8000;
        page = (DungeonObjectFlagPage *)0x80080000;
        page->objects.flags |= OBJECT_REMOVE_PENDING;
        return;

    case 10:
        next_state = transition->phase;
        next_timer = 0x14;
        transition->slide_timer = next_timer;
        transition->phase = next_state + 1;
        return;

    case 11:
        target->y.w.i = target->y.w.i - 8;
        timer = transition->slide_timer - 1;
        transition->slide_timer = timer;
        if ((timer << 16) > 0) {
            return;
        }
        if (transition->variant == 0) {
            *encounter_object_slots = 0;
        } else {
            *encounter_overlay_object = 0;
        }
        NODE_HEADER(transition)->flags |= 0x8000;
        page = (DungeonObjectFlagPage *)0x80080000;
        page->objects.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}
