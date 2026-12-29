#include "dungeon/monster/baloon.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/level/movement_limits.h"

typedef void (*LandingParticleCallback)(ScatterLandingSparksOnGridBody *, ObjectPosition *, SpriteFrameState *);

/* Give each tile in a 5-by-6 grid extending toward smaller Y a one-in-eight chance of a falling spark 256 units
 * above the source. */
void scatter_landing_sparks_on_grid(ObjectNodeHeader *source) {
    s32 x_base;
    s32 y_base;
    s32 y_random;
    s32 jitter_or_scale;
    s32 grid_y;
    s32 grid_x;
    SpriteFrameState *sprite;
    ScatterLandingSparksOnGridBody *effect_state;
    LandingParticleCallback update_callback;
    ObjectNodeHeader *particle;
    ObjectPosition *motion;

    grid_x = -2;
    update_callback = &update_landing_particle_fade;
    do {
        grid_y = -5;
        do {
            if (!(rand() & 7)) {
                particle = allocate_flagged_object_node(NODE_WITH_SPRITE);
                if (particle != NULL) {
                    particle->update_callback = update_callback;
                    jitter_or_scale = rand();
                    x_base = (u16)source->position->x.w.i + (grid_x << TILE_SHIFT);
                    particle->position->x.w.i = x_base + ((jitter_or_scale & 0x3F) - 0x20);
                    y_random = rand();
                    y_base = (u16)source->position->y.w.i + (grid_y << TILE_SHIFT);
                    particle->position->y.w.i = y_base + ((y_random & 0x3F) - 0x20);
                    particle->position->z.w.i = source->position->z.w.i - 0x100;
                    motion = particle->position;
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                    particle->position->velocity_z.v = WORLD_UNITS(32);
                    register_node(particle, draw_linked_sprites_clipped);
                    sprite = particle->sprite;
                    sprite->flags = sprite->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
                    jitter_or_scale = ONE / (func_80167088(5) + 6);
                    sprite->color.c.r = LANDING_SPARK_RED;
                    sprite->color.c.g = sprite->color.c.b = LANDING_SPARK_GREEN_BLUE;
                    sprite->scale_x = sprite->scale_y = jitter_or_scale;
                    effect_state = NODE_BODY(particle);
                    effect_state->sprite_template = particle_sprite_template;
                    sprite->source = &effect_state->sprite_template;
                }
            }
            grid_y += 1;
        } while (grid_y <= 0);
        grid_x += 1;
    } while (grid_x < 3);
}
