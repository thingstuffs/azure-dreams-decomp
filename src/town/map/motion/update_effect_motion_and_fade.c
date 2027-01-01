#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "sdk/libc.h"
#include "town/map/motion.h"
#include "town/map/short_lived_particle.h"
#include "shared/object_node.h"

/* Particle update: it rises by random steps while moving, then turns semi-transparent, slows, fades out and is
 * flagged for removal. */
void update_effect_motion_and_fade(ShortLivedParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 ticks_left;
    s16 phase;
    s16 blend_mode;
    s32 z_step;
    s32 x_velocity;
    s32 height;
    s32 x_decay;

    phase = effect->phase;
    switch (phase) {
    case SHORT_PARTICLE_ACCELERATE:
        position->x.v += position->velocity_x.v / effect->remaining_ticks;
        position->y.v += position->velocity_y.v / effect->remaining_ticks;
        ticks_left = --effect->remaining_ticks;
        blend_mode = BLEND_ADD_QUARTER;
        if (ticks_left <= 0) {
            sprite->tpage_abr = blend_mode;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->phase += 1;
        }
        break;
    case SHORT_PARTICLE_FADE: {
        s32 fade_step = -0x101010;
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        x_velocity = position->velocity_x.v;
        x_decay = x_velocity >> 1;
        position->velocity_x.v = x_velocity - x_decay;
        position->velocity_y.v -= position->velocity_y.v >> 1;
        sprite->color.word += fade_step;
        if ((u8)sprite->color.word < 0x11U) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    }
    z_step = (rand() & 7) << 15;
    height = position->z.v;
    height -= z_step;
    position->z.v = height;
    advance_sprite_animation_and_textures(sprite);
}
