#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/orbit_burst_spell.h"
#include "slus.h"

/* Increment the owner's child_updates, animate the sprite and remove it when the animation loops or ends. */
void animate_sprite_once_marking_owner_busy(LinkedCounterSpriteBody *body, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite) {
    body->owner->child_updates += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}
