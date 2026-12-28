#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/animation_views.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "slus/animation_tick_data.h"
#include "slus.h"

struct Elem {
    unsigned char b0;
    unsigned char pad1;
    unsigned char pad2;
    unsigned char pad3;
    int f4;
};

struct Dst {
    struct Elem *f0;
    unsigned char f4;
    unsigned char f5;
    unsigned char pad6;
    unsigned char pad7;
    int f8;
    int fc;
    int f10;
    unsigned short flags;
};

/* Select an entry and reset the state's entry flags and value. */
void select_record_entry_and_value(void *state_data, void *entry_data, short index) {
    struct Dst *state = state_data;
    struct Elem *entries = entry_data;
    state->f0 = entries + index;
    state->f4 = index;
    state->f5 = entries->b0;
    state->flags &= 0x9FFF;
    state->f8 = state->f0->f4;
}

/* Start the sprite on an entry of an animation table: set the frame and its ticks, clear SPRITE_ANIM_DONE and upload
 * its textures. */
void select_sprite_entry(SpriteFrameState *object, s16 table_index, s16 entry_index)
{
    AnimationFrameEntry *frame;
    set_sprite_group_frame(object, table_index, entry_index);
    frame = object->frame_entry;
    object->frame_ticks = frame->duration / animation_tick_scale;
    object->flags &= ~SPRITE_ANIM_DONE;
    upload_entry_textures(object);
}

/* Set SPRITE_DOUBLE_OFFSETS on the sprite, then select the sprite entry given by index and offset. */
void select_sprite_entry_with_flag(SpriteFrameState *sprite, short index, short offset) {
    sprite->flags |= SPRITE_DOUBLE_OFFSETS;
    select_sprite_entry(sprite, index, offset);
}
