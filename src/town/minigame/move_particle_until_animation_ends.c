#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/minigame/effect.h"

/* Move the particle by its velocity, advance its animation and mark it for removal on a loop or end marker. */
void move_particle_until_animation_ends(void *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 delta_y;
    s32 delta_z;

    delta_y = position->velocity_y.v;
    delta_z = position->velocity_z.v;
    position->x.v += position->velocity_x.v;
    position->y.v += delta_y;
    position->z.v += delta_z;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}
