#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"

#include "slus.h"

/* Move once, advance the sprite animation and textures twice, then count down to removal. */
void tick_linear_effect_with_double_refresh(ShortLivedRedSparkBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    s32 dy;
    s32 dz;

    dy = position->velocity_y.v;
    dz = position->velocity_z.v;
    position->x.v += position->velocity_x.v;
    position->y.v += dy;
    position->z.v += dz;
    advance_sprite_animation_and_textures(sprite);
    advance_sprite_animation_and_textures(sprite);
    body->ticks_remaining--;
    if (body->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
