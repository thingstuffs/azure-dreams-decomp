#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/animation_views.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "slus/animation_tick_data.h"

/* Sets the sprite's animation frame and its ticks, handles its texture uploads for the given slot and clears
 * SPRITE_ANIM_DONE. */
void set_sprite_animation_frame(SpriteFrameState *sprite, s16 frame_group, s16 frame_index, s32 slot_index) {
    AnimationFrameEntry *frame;
    u16 frame_value;
    u8 divisor;

    texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(sprite, frame_group,
                                                                                               frame_index, slot_index);
    register_sprite_slot(sprite, slot_index);

    frame = sprite->frame_entry;
    frame_value = frame->duration;
    divisor = animation_tick_scale;
    sprite->flags &= ~SPRITE_ANIM_DONE;
    sprite->frame_ticks = frame_value / divisor;
}
