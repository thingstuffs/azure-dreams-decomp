#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/animation_views.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "slus/animation_tick_data.h"

/* Selects and dispatches a frame, stores its scaled leading value, and clears flags 0x6000. */
void set_sprite_animation_frame(SpriteFrameState *sprite, s16 frame_group, s16 frame_index, s32 slot_index) {
    AnimationFrameEntry *frame;
    u16 frame_value;
    u8 divisor;

    texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(sprite, frame_group, frame_index, slot_index);
    register_sprite_slot(sprite, slot_index);

    frame = sprite->frame_entry;
    frame_value = frame->value;
    divisor = animation_tick_scale;
    sprite->flags &= ~SPRITE_ANIM_DONE;
    sprite->frame_ticks = (s32)frame_value / (s32)divisor;
}
