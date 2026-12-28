#include "dungeon/actor/salam_particles.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "engine/node/allocation.h"
#include "engine/node.h"

#include "dungeon/data.h"

/* Spawns two salam particles near the source with randomized positions and velocities. */
void spawn_salam_particles(ObjectNodeHeader *parent, s16 effect_param, s32 render_param) {
    s16 angle;
    s32 remaining;
    SalamParticleBody *effect_state;
    ObjectPosition *motion;
    ObjectNodeHeader *particle;
    SpriteFrameState *render;

    remaining = 2;
    do {
        particle = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (particle != NULL) {
            particle->update_callback = &advance_particle_motion_with_floor_collision;
            register_node(particle, project_sprite_chain);
            motion = particle->position;
            motion->x.w.i = (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            motion->y.w.i = (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            motion->z.w.i = (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            angle = rand();
            motion->velocity_x.v = rcos(angle) << 5;
            motion->velocity_y.v = rsin(angle) << 5;
            motion->velocity_z.w.i = (0 - (rand() & 7)) - 8;
            render = particle->sprite;
            effect_state = NODE_BODY(particle);
            render->scale_x = render->scale_y = ONE;
            /*
             * BUG: salam_particle_sprite_source supplies a 1x1 command at unit scale. The perspective renderer treats those
             * extents as world units, making these particles too small at the combat camera distance.
             * Found and documented by the Azure Dreams community
             * (adrando.com/guide/bugs.html).
             */
            render->source = &salam_particle_sprite_source;
            render->color.word = render_param;
            render->depth_bias = 8;
            effect_state->source_facing = effect_param;
            effect_state->lifetime = (rand() & 0xFF) | 0x80;
        }
        remaining -= 1;
    } while (remaining > 0);
}
