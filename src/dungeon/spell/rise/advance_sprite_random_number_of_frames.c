#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/orbit_burst_spell.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

#include "sdk/rand.h"

/* Mark its spell busy, run one to four animation updates of the flight sprite and remove it when the animation is
 * done. */
void update_flight_sprite_at_random_rate(LinkedCounterSpriteBody *body, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite) {
    s32 random_value;
    s16 update_count;
    s16 update_index;
    s16 next_index;

    body->owner->child_updates++;
    sprite->angle_z = 0;

    random_value = rand();
    update_count = (random_value % 4) + 1;

    update_index = 0;
    if (update_count > 0) {
        do {
            advance_sprite_animation_and_textures(sprite);
            next_index = update_index + 1;
            update_index = next_index;
        } while (next_index < update_count);
    }

    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}
