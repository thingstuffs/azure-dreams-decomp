#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "records/Rec_func_800D4BD4_arg1.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "dungeon/effect/shade_callbacks_api.h"
#include "dungeon/effect/shade.h"



/* cfail-repair: tf7-phase1-cache-v3 */

/* Emit randomized particles at the parent-relative position and expire the emitter when its lifetime ends. */
void emit_randomized_relative_particles(Rec_func_800D4BD4_arg1 *emitter, ObjectPosition *position, s32 spawn_context) {
    s32 particle_index;
    u16 tick_or_offset;
    u16 life_left;
    s16 coord;
    s16 particle_size;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_motion;
    void (*particle_update)(FadingMotionParticleBody *, ObjectPosition *, SpriteFrameState *);
    ObjectNodeHeader *particle;
    FadingMotionParticleBody *particle_state;

    parent = emitter->unk_24;
    position->x.w.i = (s16) (parent->position->x.unsigned_parts.integer
        + emitter->unk_3C);
    position->y.w.i = (s16) (parent->position->y.unsigned_parts.integer
        + emitter->unk_3E);
    position->z.w.i = (s16) (parent->position->z.unsigned_parts.integer
        + emitter->unk_40);
    tick_or_offset = emitter->unk_16 + 1;
    emitter->unk_16 = tick_or_offset;
    if ((s16) tick_or_offset < 0x14) {
        particle_index = 0;
        particle_size = 0x20;
        particle_update = update_phased_jitter_effect;
        do {
            particle = allocate_flagged_object_node(0x212);
            if (particle != NULL) {
                init_fading_particle_from_emitter(particle, emitter, position, spawn_context);
                particle_state = NODE_BODY(particle);
                particle_state->remaining_ticks = particle_size;
                particle_state->initial_ticks = particle_size;
                particle->update_callback = particle_update;
                particle_motion = particle->position;
                tick_or_offset = rand() & 0x3F;
                coord = particle_motion->x.w.i;
                coord = coord - 0x1F;
                particle_motion->x.w.i = coord + tick_or_offset;
                tick_or_offset = rand() & 0x3F;
                coord = particle_motion->y.w.i;
                coord = coord - 0x1F;
                particle_motion->y.w.i = coord + tick_or_offset;
                tick_or_offset = rand() & 0x1F;
                particle_motion->z.w.i = (s16) (particle_motion->z.w.i - tick_or_offset);
                particle_motion->velocity_z.v = ((0 - ((rand() & 0xFFFF) + 0x10000)) * 2);
            }
            particle_index += 1;
        } while (particle_index < 4);
    }
    life_left = emitter->unk_1E - 1;
    emitter->unk_1E = life_left;
    if ((life_left << 0x10) <= 0) {
        NODE_HEADER(emitter)->flags = (u16) (NODE_HEADER(emitter)->flags | 0x8000);
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        g_dungeon_status.activity_counts.parts.pending_action_count = ((u16)g_dungeon_status.activity_counts.parts.pending_action_count) - 1;
    }
}
