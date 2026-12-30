#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/orbit_burst_spell.h"
#include "slus.h"

/* Count itself in its owner's busy count, animate the sprite and remove it when the animation loops or ends. */
void animate_sprite_once_marking_owner_busy(LinkedCounterSpriteBody *body, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite) {
    body->owner->busy += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}
