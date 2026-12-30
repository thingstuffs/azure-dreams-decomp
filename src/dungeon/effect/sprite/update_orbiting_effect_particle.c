#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/effect/sprite_callbacks_api.h"

/* OrbitingEffectParticleBody.phase drives the swarm particle motion and color. */
enum OrbitParticlePhase {
    ORBIT_PARTICLE_LAUNCH = 0, /* Pick a height, radial speed and starting angle */
    ORBIT_PARTICLE_EXPAND = 1, /* Move outward and brighten while turning faster */
    ORBIT_PARTICLE_CRUISE = 2, /* Turn at a fixed rate until the timer runs out */
    ORBIT_PARTICLE_CONTRACT = 3, /* Reverse half the launch motion and brighten on the way inward */
    ORBIT_PARTICLE_BRIGHTEN = 4, /* Accelerate and brighten until the sprite switches to quarter addition */
    ORBIT_PARTICLE_RISE_AND_FADE = 5, /* Rise, shrink the orbit and dim the sprite */
    ORBIT_PARTICLE_REMOVE = 6, /* Mark the faded particle for removal */
};

/* Updates a rotating effect's motion, color, and lifetime. */
void update_orbiting_effect_particle(OrbitingEffectParticleBody *effect, ObjectPosition *position,
                                     SpriteFrameState *sprite) {
    s32 height_offset;
    SpriteFrameState *particle_sprite = sprite;
    s32 angle_step;
    s32 ticks_left;
    s32 turn;

    effect->ticks--;
    advance_sprite_animation_and_textures(particle_sprite);
    switch (effect->phase) {
    default:
        position->x.w.i = effect->origin.x + ((rsin(effect->angle) * effect->radius.w.i) >>
                                              12);
        position->y.w.i = effect->origin.y + ((rcos(effect->angle) * effect->radius.w.i) >>
                                              12);
        return;
    case ORBIT_PARTICLE_LAUNCH:
        effect->ticks = 16;
        height_offset = (rand() % 96) - 48;
        position->velocity_z.v = (height_offset << 16) / effect->ticks;
        effect->radius_step = (SquareRoot0(0x900 - (height_offset * height_offset)) << 16) / effect->ticks;
        effect->angle = rand();
        effect->phase++;
    /* fallthrough */
    case ORBIT_PARTICLE_EXPAND:
        position->z.v += position->velocity_z.v;
        effect->radius.v += effect->radius_step;
        particle_sprite->color.word += 0x00040404;
        ticks_left = effect->ticks;
        angle_step = 0x20 - ticks_left;
        turn = effect->turn_direction;
        angle_step <<= 3;
        effect->angle += angle_step * turn;
        if (effect->ticks >= 0) {
            break;
        }
        effect->ticks = 20;
        effect->phase++;
        break;
    case ORBIT_PARTICLE_CRUISE:
        effect->angle += effect->turn_direction * 0x140;
        if (effect->ticks > 0) {
            break;
        }
        effect->ticks = 28;
        effect->phase++;
        break;
    case ORBIT_PARTICLE_CONTRACT:
        position->z.v -= position->velocity_z.v >> 1;
        effect->radius.v -= effect->radius_step >> 1;
        particle_sprite->color.word += 0x30303;
        effect->angle += (((28 - effect->ticks) * 8) + 0x140) * effect->turn_direction;
        if (effect->ticks > 0) {
            break;
        }
        effect->ticks = 0;
        effect->phase++;
        break;
    case ORBIT_PARTICLE_BRIGHTEN:
        effect->angle += (((0 - effect->ticks) * 0x10) + 0x1E0) * effect->turn_direction;
        particle_sprite->color.word += 0x40404;
        if ((u8)particle_sprite->color.word < 0xF1U) {
            break;
        }
        particle_sprite->tpage_abr = BLEND_ADD_QUARTER;
        position->velocity_z.w.i = 0 - (rand() & 3);
        effect->phase++;
        break;
    case ORBIT_PARTICLE_RISE_AND_FADE:
        position->z.v += position->velocity_z.v;
        position->velocity_z.v -= (rand() & 0xFFF) << 6;
        effect->radius.v -= 0x8000;
        effect->angle += (((0 - effect->ticks) * 0x10) + 0x1E0) * effect->turn_direction;
        particle_sprite->color.word += 0xFFE7E7E8;
        if ((u8)particle_sprite->color.word >= 0x18U) {
            break;
        }
        effect->phase++;
        break;
    case ORBIT_PARTICLE_REMOVE:
        NODE_MARK_REMOVE(effect);
    }
    position->x.w.i = effect->origin.x + ((rsin(effect->angle) * effect->radius.w.i) >>
                                          12);
    position->y.w.i = effect->origin.y + ((rcos(effect->angle) * effect->radius.w.i) >>
                                          12);
}
