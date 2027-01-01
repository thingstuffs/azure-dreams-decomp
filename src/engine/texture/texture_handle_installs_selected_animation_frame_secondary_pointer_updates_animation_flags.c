#include "common.h"
#include "engine/texture.h"
#include "shared/animation_views.h"

/*
 * Sets the sprite's frame and part list from an animation table entry, clears SPRITE_UPDATED_THIS_FRAME and sets
 * SPRITE_UPLOAD_ONCE.
 */
void set_sprite_frame_and_request_upload(
    SpriteFrameState *sprite, s16 animation_index, s16 frame_index, s32 unused_context) {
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
