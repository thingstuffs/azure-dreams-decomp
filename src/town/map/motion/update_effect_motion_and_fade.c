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
void update_effect_motion_and_fade(ShortLivedParticleBody *effect, ObjectPosition *motion_data, SpriteFrameState *display_data) {
    s16 ticks_left;
    s16 phase_value;
    s32 random_drop;
    s32 x_velocity;
    s32 height;
    s32 x_decay;

    phase_value = effect->phase;
    switch (phase_value) {
    case 0:
        motion_data->x.v += motion_data->velocity_x.v / effect->remaining_ticks;
        motion_data->y.v += motion_data->velocity_y.v / effect->remaining_ticks;
        ticks_left = --effect->remaining_ticks;
        phase_value = BLEND_ADD_QUARTER;
        if (ticks_left <= 0) {
            display_data->tpage_abr = phase_value;
            display_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->phase += 1;
        }
        break;
    case 1: {
        s32 fade_step = -0x101010;
        motion_data->x.v += motion_data->velocity_x.v;
        motion_data->y.v += motion_data->velocity_y.v;
        x_velocity = motion_data->velocity_x.v;
        x_decay = x_velocity >> 1;
        motion_data->velocity_x.v = x_velocity - x_decay;
        motion_data->velocity_y.v -= motion_data->velocity_y.v >> 1;
        display_data->color.word += fade_step;
        if ((u8) display_data->color.word < 0x11U) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    }
    random_drop = (rand() & 7) << 0xF;
    height = motion_data->z.v;
    height -= random_drop;
    motion_data->z.v = height;
    advance_sprite_animation_and_textures(display_data);
}
