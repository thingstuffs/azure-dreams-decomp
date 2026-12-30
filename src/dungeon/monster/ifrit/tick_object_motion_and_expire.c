#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/ifrit.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Subtract the color step, move the particle, mark it for removal if its lifetime expires, then advance its
 * animation. */
void tick_object_motion_and_expire(ActorImpactEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    sprite->color.word -= body->color_step;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;

    body->lifetime--;
    if (body->lifetime <= 0) {
        NODE_MARK_REMOVE(body);
    }

    advance_sprite_animation_and_textures(sprite);
}
