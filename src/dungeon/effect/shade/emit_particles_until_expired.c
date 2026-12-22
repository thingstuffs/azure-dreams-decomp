#include "shared/entity.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/particle.h"

struct ObjectNodeHeader;
#include "shared/object_node.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "dungeon/effect/emission_data.h"





/* Emit particles around the parent position and retire the emitter when its lifetime expires. */
void emit_particles_until_expired(TimedParticleEmitter *emitter, ObjectPosition *position, s32 init_param) {
    s32 particle_index;
    u16 age;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_motion;
    ObjectNodeHeader *particle;
    FadingMotionParticleBody *particle_state;

    parent = emitter->anchor;
    position->x.w.i =
        (parent->position->x.w.i +
              emitter->offset_x);
    position->y.w.i =
        (parent->position->y.w.i +
              emitter->offset_y);
    position->z.w.i =
        (parent->position->z.w.i +
              emitter->offset_z);
    emitter->age++;
    if ((s16)emitter->age < 0x14) {
        for (particle_index = 0; particle_index < 4; particle_index++) {
            particle = allocate_flagged_object_node(0x212);
            if (particle != NULL) {
                init_fading_particle_from_emitter(particle, emitter, position, init_param);
                particle_state = NODE_BODY(particle);
                particle_state->remaining_ticks = 0xA;
                particle_state->initial_ticks = 0xA;
                particle->update_callback = advance_damped_effect_motion;
                particle_motion = particle->position;
                particle_motion->velocity_x.v =
                    ((rand() & 0x7FFF) - 0x4000) << 7;
                particle_motion->velocity_y.v =
                    ((rand() & 0x7FFF) - 0x4000) << 7;
                particle_motion->velocity_z.v =
                    ((rand() & 0x7FFF) - 0x4000) << 7;
                particle_motion->z.w.i =
                    (u16)particle_motion->z.w.i -
                    (entity_height_offsets[emitter->source->height_index] >> 1);
            }
        }
    }
    emitter->lifetime--;
    if ((s16)emitter->lifetime <= 0) {
        NODE_HEADER(emitter)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}
