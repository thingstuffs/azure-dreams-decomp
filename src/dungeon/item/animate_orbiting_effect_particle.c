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

/* Moves a particle around its emitter through three stages, changing its size and brightness, and removes it at the
 * end. */
void animate_orbiting_effect_particle(OrbitingParticleBody *body, ObjectPosition *motion, SpriteFrameState *sprite) {
    u16 next_phase;
    s16 next_angle;
    s32 height_product;
    s16 stage;
    u8 old_brightness;
    s32 brightness;
    s32 old_pair_value;
    u16 pair_value;
    u8 brightness_3;
    u8 brightness_2;
    s16 ticks_left;

    stage = body->stage;
    switch (stage) {
    case 0:
        old_brightness = sprite->color.c.b;
        brightness = old_brightness + (((body->flickering != 0 ? 0xf0 : 0x40) - old_brightness) / body->ticks_left);
        old_pair_value = sprite->scale_y;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        pair_value = old_pair_value + (((body->flickering != 0 ? 0x100 : 0x400) - old_pair_value) / body->ticks_left);
        sprite->scale_x = sprite->scale_y = pair_value;
        motion->velocity_z.v -= 0x200;
        if ((body->ticks_left = body->ticks_left - 1) <= 0) {
            body->ticks_left = 8;
            body->stage++;
        }
        break;

    case 1:
        motion->velocity_z.v += 0x1800;
        if (body->flickering != 0) {
            if (rand() & 3) {
                brightness_3 = 0x10;
            } else {
                brightness_3 = 0xf0;
            }
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness_3;
        }
        if ((body->ticks_left = body->ticks_left - 1) <= 0) {
            body->ticks_left = 0x20;
            body->stage++;
        }
        break;

    case 2:
        motion->velocity_z.v += 0x2000;
        if (body->flickering != 0) {
            if ((rand() & 3) == 0) {
                ticks_left = body->ticks_left;
                brightness_2 = (ticks_left * 15) >> 1;
            } else {
                brightness_2 = 0x10;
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
    motion->x.w.i = body->orbit_center->x.w.i + ((rcos(next_angle) * body->radius) >> 12);

    height_product = rsin(body->angle) * body->radius;
    motion->y.w.i = body->orbit_center->y.w.i + (height_product >> 12);
    motion->z.v += motion->velocity_z.v;
}
