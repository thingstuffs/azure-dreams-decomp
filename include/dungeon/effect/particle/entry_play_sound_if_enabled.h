#ifndef DUNGEON_EFFECT_PARTICLE_ENTRY_PLAY_SOUND_IF_ENABLED_H
#define DUNGEON_EFFECT_PARTICLE_ENTRY_PLAY_SOUND_IF_ENABLED_H

#include "dungeon/effect/spell_effect.h"

/* Direction-indexed horizontal steps used when spawning the particle chain. */
typedef struct AttachedParticleStep {
    s16 x;
    u16 y;
} AttachedParticleStep;

typedef struct AttachedParticleSteps {
    AttachedParticleStep direction[8];
} AttachedParticleSteps;

/* Spell state for attachment tracking and directional particle spawning. */
typedef struct AttachedParticleChainSpellBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x72];
    s16 direction;
    u8 pad_80[0x2];
    u16 frame_count;
    s16 phase_timer;
    s16 end_time;
    s16 lead_marker;
    u8 pad_8A[0x6];
    struct ObjectNodeHeader *lead_node;
    ObjectPosition *lead_position;
    u8 pad_98[0x10];
    u8 front_tile_x;
    u8 front_tile_y;
    u8 pad_AA[0x6];
    s32 spawn_x;
    s32 spawn_y;
    s32 spawn_z;
} AttachedParticleChainSpellBody;

/* Body used by the three spark allocations in update_spark_emitter_effect. */
typedef struct SparkMotionBody {
    u8 pad_00[2];
    s16 remaining_ticks;
    u8 pad_04[0x14];
    s16 anim_mode;
    s16 anim_period;
    u16 anim_tick;
    u8 pad_1E[0x3A];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} SparkMotionBody;

void accumulate_effect_motion(SparkMotionBody *state, ObjectPosition *position, SpriteFrameState *sprite);

struct DirectionalParticleChainBody;
struct ObjectPosition;

/* Linked copy of update_spark_emitter_effect. */
void func_800246DC(struct DirectionalParticleChainBody *, struct ObjectPosition *);


extern AttachedParticleSteps attached_particle_points;

#endif
