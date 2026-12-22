#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/shade.h"
#include "slus.h"

/* Advance the rising sprite until its animation finishes. */
void update_vertical_drift_effect(VerticalDriftBody *body, ObjectPosition *motion, SpriteFrameState *sprite) {
    body->owner->active_child_count++;
    body->age++;
    motion->z.v += -0xA0000;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
