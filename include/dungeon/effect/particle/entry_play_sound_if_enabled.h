#ifndef DUNGEON_EFFECT_PARTICLE_ENTRY_PLAY_SOUND_IF_ENABLED_H
#define DUNGEON_EFFECT_PARTICLE_ENTRY_PLAY_SOUND_IF_ENABLED_H

#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/effect/spell_effect.h"

/* Spell state for attachment tracking and directional particle spawning. */
typedef struct AttachedParticleChainSpellBody {
    /* PAD: Bytes 0x0C-0x7D, 0x80-0x81, 0x8A-0x8F, 0x98-0xA7, 0xAA-0xAF keep the body layout. Nothing uses them after the node is cleared. */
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

/* Body used by the three spark allocations in update_fire_attack_spark_chain. */
typedef struct SparkMotionBody {
    u8 pad_00[2];
    s16 remaining_ticks;
    u8 pad_04[0x14];
    s16 anim_mode;
    s16 anim_period;
    s16 anim_tick;
    u8 pad_1E[0x3A];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} SparkMotionBody;

void accumulate_effect_motion(SparkMotionBody *body, ObjectPosition *position, SpriteFrameState *sprite);

struct DirectionalParticleChainBody;
struct ObjectPosition;

/* Linked copy of update_fire_attack_spark_chain. */
void func_800246DC(struct DirectionalParticleChainBody *, struct ObjectPosition *);


extern SpriteDirectionSteps attached_particle_direction_steps;

#endif
