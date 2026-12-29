#include "town/map/animation.h"
#include "town/map/burst_particle_body.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/position_views.h"
#include "slus.h"
#include "town/map/motion.h"

/* Burst particle update: in phase 0 it grows and brightens as it nears its target, in phase 1 it flies, slows and
 * fades; after either it is removed. */
void update_effect_motion_size_and_brightness(TownBurstParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 fade_end_state;
    s32 grow_end_state;
    u16 size;
    ObjectPosition *motion;

    body->ticks_left--;
    advance_sprite_animation_and_textures(sprite);
    switch (body->phase) {
    case BURST_PARTICLE_GATHER:
        size = sprite->scale_y + 0x80;
        sprite->scale_x = sprite->scale_y = size;
        sprite->color.word += 0x80808;
        position->x.w.i += (body->target_x - position->x.w.i) >> 2;
        position->y.w.i += (body->target_y - position->y.w.i) >> 2;
        position->z.w.i += (body->target_z - position->z.w.i) >> 2;
        grow_end_state = BURST_PARTICLE_REMOVE;
        if (!(body->ticks_left > 0)) {
            body->phase = grow_end_state;
        }
        return;

    case BURST_PARTICLE_SCATTER:
        motion = position;
        motion->x.v = motion->x.v + motion->velocity_x.v;
        motion->y.v = motion->y.v + motion->velocity_y.v;
        motion->z.v = motion->z.v + motion->velocity_z.v;
        motion->velocity_x.v = motion->velocity_x.v - (motion->velocity_x.v >> 3);
        motion->velocity_y.v = motion->velocity_y.v - (motion->velocity_y.v >> 3);
        motion->velocity_z.v = motion->velocity_z.v - (motion->velocity_z.v >> 3);
        sprite->color.word += 0xFFF7F7F8;
        fade_end_state = BURST_PARTICLE_REMOVE;
        if ((u8) sprite->color.word == 0) {
            body->phase = fade_end_state;
            return;
        }
        return;

    case BURST_PARTICLE_REMOVE:
        NODE_MARK_REMOVE(body);
        return;
    default:
        return;
    }
}
