/* Town sprite animation: advance it unless it is held, or end the hold and select a frame. */

#include "common.h"
#include "town/system/sprite_animation_hold_and_frame_selection.h"
#include "engine/graphics.h"
#include "slus.h"
#include "town/system.h"

/* Advances the sprite animation only while the object's animation_hold is zero. */
void advance_sprite_unless_held(TownObjectRecord *object, struct SpriteFrameState *sprite, s32 unused_a, s32 unused_b) {
    if (object->animation_hold == 0) {
        advance_sprite_animation_and_textures(sprite);
    }
}

/* End the animation hold and select the sprite frame.
 * frames_or_group holds the frames or, when the object has shared_animation, the number of a sprite group. */
void clear_animation_hold_and_select_sprite_frame(TownObjectRecord *object, struct SpriteFrameState *sprite,
                                                  TownAnimationSource frames_or_group, s16 frame_index) {
    object->animation_hold = 0;
    if (object->shared_animation == 0) {
        select_record_entry_and_value(sprite, frames_or_group.frames, frame_index);
        return;
    }
    select_sprite_entry(sprite, frames_or_group.group, frame_index);
}
