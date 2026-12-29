#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"

#include "slus.h"

/* Move once, advance the sprite animation and textures twice, then count down to removal. */
void tick_linear_effect_with_double_refresh(ShortLivedRedSparkBody *body, ObjectPosition *pos, SpriteFrameState *sprite)
{
    s32 dy;
    s32 dz;

    dy = pos->velocity_y.v;
    dz = pos->velocity_z.v;
    pos->x.v += pos->velocity_x.v;
    pos->y.v += dy;
    pos->z.v += dz;
    advance_sprite_animation_and_textures(sprite);
    advance_sprite_animation_and_textures(sprite);
    body->ticks_remaining--;
    if (body->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
