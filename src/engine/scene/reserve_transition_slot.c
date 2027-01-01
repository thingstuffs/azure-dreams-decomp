#include "common.h"
#include "shared/transition_slots.h"
#include "engine/scene.h"

/* Initializes the last free slot and returns its index, or -1 if all eight slots are occupied. */
s16 reserve_transition_slot(s16 fade_type, s16 duration) {
    s32 slot_index;
    TransitionSlot *slot;

    for (slot_index = 7; slot_index >= 0; slot_index--) {
        slot = &runtime_transition_slots[slot_index];
        if (slot->type == SCREEN_FADE_FREE) {
            slot->type = fade_type;
            slot->elapsed_frames = 0;
            slot->duration = duration;
            slot->blend_mode = SCREEN_FADE_SUBTRACT;
            return slot_index;
        }
    }
    return -1;
}
