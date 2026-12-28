#include "common.h"
#include "shared/transition_slots.h"
#include "engine/scene.h"

/* Initializes the last free slot and returns its index, or -1 if all eight slots are occupied. */
s16 reserve_transition_slot(s16 slot_id, s16 slot_value)
{
    s32 slot_index;
    TransitionSlot *slot;

    for (slot_index = 7; slot_index >= 0; slot_index--) {
        slot = &runtime_transition_slots[slot_index];
        if (slot->type == SCREEN_FADE_FREE) {
            slot->type = slot_id;
            slot->elapsed_frames = 0;
            slot->duration = slot_value;
            slot->blend_mode = 0;
            return slot_index;
        }
    }
    return -1;
}
