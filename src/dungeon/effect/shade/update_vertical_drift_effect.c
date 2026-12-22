#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/shade.h"
#include "slus.h"

/* Advance the rising sprite until its animation finishes. */
void update_vertical_drift_effect(VerticalDriftBody *entry, ObjectPosition *motion, SpriteFrameState *sprite) {
    DirectedMovementSpell *owner;

    owner = entry->owner;
    owner->active_child_count = (u16)(owner->active_child_count + 1);
    entry->age = (u16)(entry->age + 1);
    motion->z.v = (s32)(motion->z.v + 0xFFF60000);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_HEADER(entry)->flags = (u16) (NODE_HEADER(entry)->flags | NODE_REMOVE);
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
