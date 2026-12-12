#include "common.h"
#include "engine/texture.h"
#include "engine/texture/frame_selection.h"

/*
 * Selects the indexed animation frame and its data, saves the frame index as a byte, and clears
 * flag 0x40 while setting flag 0x20.
 */
void texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(SpriteFrameSelection *object, s16 animation_index, s16 frame_index, s32 unused_context) {
    AnimationFrameEntry **frame_table = (*object->resource)->parts.list;
    AnimationFrameEntry *frame_base = frame_table[animation_index];
    AnimationFrameEntry *frame = &frame_base[frame_index];
    void *frame_data;

    object->frame_entry = frame;
    frame_data = frame->source;
    object->frame_index = (s8)frame_index;
    object->flags = (object->flags & ~0x40) | 0x20;
    object->source = frame_data;
}
