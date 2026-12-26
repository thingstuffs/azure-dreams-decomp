#include "common.h"
#include "engine/texture.h"
#include "shared/animation_views.h"

/*
 * Selects the indexed animation frame and its data, saves the frame index as a byte, and clears
 * flag 0x40 while setting flag 0x20.
 */
void texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(SpriteFrameState *sprite, s16 animation_index, s16 frame_index, s32 unused_context) {
    SpriteFrameGroup *frame_table = (*sprite->animation_resource)->parts.list.groups;
    AnimationFrameEntry *frame_base = frame_table[animation_index].entries;
    AnimationFrameEntry *frame = &frame_base[frame_index];
    void *frame_data;

    sprite->frame_entry = frame;
    frame_data = frame->source.commands;
    sprite->frame_index = frame_index;
    sprite->flags = (sprite->flags & ~SPRITE_UPDATED_THIS_FRAME) | SPRITE_UPLOAD_ONCE;
    sprite->source = frame_data;
}
