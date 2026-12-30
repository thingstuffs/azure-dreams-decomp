#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "dungeon/effect/shade_callbacks_api.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/particle.h"

/* Emit randomized particles at the parent-relative position and expire the emitter when its lifetime ends. */
void emit_randomized_relative_particles(TimedParticleEmitter *emitter, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s32 particle_index;
    u16 jitter;
    s16 coord;
    s16 lifetime;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_motion;
    void (*particle_update)(FadingMotionParticleBody *, ObjectPosition *, SpriteFrameState *);
    ObjectNodeHeader *particle;
    FadingMotionParticleBody *particle_state;

    parent = emitter->anchor;
    position->x.w.i = (parent->position->x.w.i +
                       emitter->offset_x);
    position->y.w.i = (parent->position->y.w.i +
                       emitter->offset_y);
    position->z.w.i = (parent->position->z.w.i +
                       emitter->offset_z);
    emitter->age++;
    if (emitter->age < 20) {
        particle_index = 0;
        lifetime = 32;
        particle_update = update_phased_jitter_effect;
        while (particle_index < 4) {
            particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (particle != NULL) {
                init_fading_particle_from_emitter(particle, emitter, position, sprite);
                particle_state = NODE_BODY(particle);
                particle_state->remaining_ticks = lifetime;
                particle_state->initial_ticks = lifetime;
                particle->update_callback = particle_update;
                particle_motion = particle->position;
                jitter = rand() & 0x3F;
                coord = particle_motion->x.w.i - 0x1F;
                particle_motion->x.w.i = coord + jitter;
                jitter = rand() & 0x3F;
                coord = particle_motion->y.w.i - 0x1F;
                particle_motion->y.w.i = coord + jitter;
                jitter = rand() & 0x1F;
                particle_motion->z.w.i -= jitter;
                particle_motion->velocity_z.v = ((0 - ((rand() & 0xFFFF) + 0x10000)) * 2);
            }
            particle_index += 1;
        }
    }
    emitter->lifetime--;
    if (emitter->lifetime <= 0) {
        NODE_MARK_REMOVE(emitter);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}
