#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/item.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/item_callbacks_api.h"
#include "dungeon/item/effect.h"

#define ORBIT_PARTICLE_BRIGHT 0xF0
#define ORBIT_PARTICLE_FLASH_LOW 0x10
#define ORBIT_PARTICLE_STEADY_LEVEL 0x40

/* OrbitingParticleBody.stage controls movement and lifetime. */
enum OrbitParticleStage {
    ORBIT_PARTICLE_TWEEN = 0, /* Approach the target brightness and scale while accelerating upward */
    ORBIT_PARTICLE_ACCELERATE_DOWN = 1, /* Accelerate downward for eight ticks and flash the flickering particle */
    /* Increase downward acceleration and remove the particle when the last timer ends */
    ORBIT_PARTICLE_FALL_AND_EXPIRE = 2,
};

/* Moves a particle around its emitter through three stages, changing its size and brightness, and removes it at the
 * end. */
void animate_orbiting_effect_particle(OrbitingParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 next_phase;
    s16 next_angle;
    s32 y_product;
    s16 stage;
    u8 old_brightness;
    s32 brightness;
    s32 old_scale;
    u16 scale;
    u8 brightness_3;
    u8 brightness_2;
    s16 ticks_left;

    stage = body->stage;
    switch (stage) {
    case ORBIT_PARTICLE_TWEEN:
        old_brightness = sprite->color.c.b;
        brightness =
            old_brightness +
            (((body->flickering != ORBIT_PARTICLE_STEADY ? 0xf0 : ORBIT_PARTICLE_STEADY_LEVEL) - old_brightness) /
             body->ticks_left);
        old_scale = sprite->scale_y;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        scale = old_scale + (((body->flickering != ORBIT_PARTICLE_STEADY ? 0x100 : 0x400) - old_scale) /
                             body->ticks_left);
        sprite->scale_x = sprite->scale_y = scale;
        position->velocity_z.v -= 0x200;
        if ((body->ticks_left = body->ticks_left - 1) <= 0) {
            body->ticks_left = 8;
            body->stage++;
        }
        break;

    case ORBIT_PARTICLE_ACCELERATE_DOWN:
        position->velocity_z.v += 0x1800;
        if (body->flickering != ORBIT_PARTICLE_STEADY) {
            if (rand() & 3) {
                brightness_3 = ORBIT_PARTICLE_FLASH_LOW;
            } else {
                brightness_3 = ORBIT_PARTICLE_BRIGHT;
            }
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness_3;
        }
        if ((body->ticks_left = body->ticks_left - 1) <= 0) {
            body->ticks_left = 32;
            body->stage++;
        }
        break;

    case ORBIT_PARTICLE_FALL_AND_EXPIRE:
        position->velocity_z.v += 0x2000;
        if (body->flickering != ORBIT_PARTICLE_STEADY) {
            if ((rand() & 3) == 0) {
                ticks_left = body->ticks_left;
                brightness_2 = (ticks_left * 15) >> 1;
            } else {
                brightness_2 = ORBIT_PARTICLE_FLASH_LOW;
            }
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness_2;
        }
        if ((body->ticks_left = body->ticks_left - 1) <= 0) {
            NODE_MARK_REMOVE(body);
        }
        break;
    }

    if (body->radius < body->max_radius) {
        body->radius += 2;
        if (body->max_radius < body->radius) {
            body->radius = body->max_radius;
        }
    }

    next_phase = ++body->phase;
    next_angle = body->angle + (rsin((next_phase << 16) >> 8) >> 6);
    body->angle = next_angle;
    position->x.w.i = body->orbit_center->x.w.i + ((rcos(next_angle) * body->radius) >> 12);

    y_product = rsin(body->angle) * body->radius;
    position->y.w.i = body->orbit_center->y.w.i + (y_product >> 12);
    position->z.v += position->velocity_z.v;
}
