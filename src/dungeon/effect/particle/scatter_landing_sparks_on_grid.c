#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"
#include "engine/node.h"
#include "sdk/libc.h"

typedef void (*LandingParticleCallback)(ScatterLandingSparksOnGridBody *, ObjectPosition *, SpriteFrameState *);

s32 func_80167088(s32);

   /* ((S_8016604C_0 *)arg0)->unk_08 in scatter_landing_sparks_on_grid */

/* Spawn particles at random positions in a grid around the source. */
void scatter_landing_sparks_on_grid(ObjectNodeHeader *source) {
    s32 x_base;
    s32 y_base;
    s32 y_random;
    s32 jitter_or_scale;
    s32 grid_y;
    s32 grid_x;
    SpriteFrameState *sprite;
    ScatterLandingSparksOnGridBody *effect_state;
    LandingParticleCallback effect_data;
    ObjectNodeHeader *particle;
    ObjectPosition *motion;

    grid_x = -2;
    effect_data = &update_landing_particle_fade;
    do {
        grid_y = -5;
        do {
            if (!(rand() & 7)) {
                particle = allocate_flagged_object_node(0x12);
                if (particle != NULL) {
                    (particle->update_callback) = effect_data;
                    jitter_or_scale = rand();
                    x_base = source->position->x.unsigned_parts.integer + (grid_x << 6);
                    x_base -= 0x20;
                    particle->position->x.w.i = (s16) (x_base + (jitter_or_scale & 0x3F));
                    y_random = rand();
                    y_base = source->position->y.unsigned_parts.integer + (grid_y << 6);
                    y_base -= 0x20;
                    particle->position->y.w.i = (s16) (y_base + (y_random & 0x3F));
                    particle->position->z.w.i = (s16) (source->position->z.unsigned_parts.integer - 0x100);
                    motion = particle->position;
                    motion->velocity_y.v = 0;
                    motion->velocity_x.v = 0;
                    particle->position->velocity_z.v = 0x200000;
                    register_node(particle, draw_linked_sprites_clipped);
                    sprite = particle->sprite;
                    sprite->flags = (u16) (sprite->flags & 0xFFF3);
                    jitter_or_scale = 0x1000 / (s32) (func_80167088(5) + 6);
                    sprite->color.c.r = 0xFF;
                    sprite->color.c.b = 0x20;
                    sprite->color.c.g = 0x20;
                    sprite->scale_y = (s16) jitter_or_scale;
                    sprite->scale_x = (s16) jitter_or_scale;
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
