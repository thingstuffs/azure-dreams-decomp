#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"


/* Raises the spiral controller's active count, grows the sprite and removes the node when its animation ends. */
void update_growing_sprite_effect(GrowingSparkBody *spark, ObjectPosition *unused, SpriteFrameState *state) {
    SpiralEffectController *owner;
    u16 next_value;

    owner = spark->owner;
    owner->active++;
    next_value = state->scale_y + 0x800;
    state->scale_y = next_value;
    state->scale_x = next_value;
    advance_sprite_animation_and_textures(state);
    if (state->flags & SPRITE_ANIM_DONE) {
        NODE_HEADER(spark)->flags |= NODE_REMOVE;
        object_flag_block.flags = (s32)(object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
