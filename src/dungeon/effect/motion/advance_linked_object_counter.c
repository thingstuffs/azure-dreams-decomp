#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/orbit_burst_spell.h"
#include "slus.h"

/* Increment the linked object's counter, process the target, and propagate its status flags. */
void advance_linked_object_counter(LinkedCounterSpriteBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    body->owner->busy += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}
