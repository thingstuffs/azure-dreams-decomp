#ifndef DUNGEON_OVL_18E8800_H
#define DUNGEON_OVL_18E8800_H
#include "engine/graphics.h"
struct ActorRecord;
#include "dungeon/effect/sprite/directional_entries.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/object_flags.h"
#include "shared/slus_callbacks.h"
#include "modules/dungeon_native_abi.h"
#include "sdk/libc.h"
#include "dungeon/actor/state.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
struct ObjectPosition;

/* This spell follows its spawned projectile until the child requests removal. */
typedef struct AttachedProjectileSpellBody {
    /* PAD: Bytes 0x0C-0x7D, 0x80-0x81, 0x8A-0x9F, 0xA2-0xA7 keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader spell;
    u8 pad_0C[0x72];
    s16 direction;
    u8 pad_80[2];
    u16 frame_count;
    u16 timer;
    s16 end_time;
    s16 tracking_state;
    u8 pad_8A[0x16];
    u8 tile_x;
    u8 tile_y;
    u8 pad_A2[6];
    struct ObjectNodeHeader *child;
    ObjectPosition *child_position;
} AttachedProjectileSpellBody;
typedef struct ParticleSpawningEffectBody {
    s16 phase;
    s16 ticks;
    u8 pad_04[4];
    s16 has_target;
    s16 chain_index;
    u8 pad_0C[9];
    u8 variant;
    u16 direction;
    u8 pad_18[0x14];
    ActorRecord *source;
    ActorRecord *target;
    u8 pad_34[0x24];
    s32 step_x;
    s32 step_y;
    s32 step_z;
} ParticleSpawningEffectBody;
/* Body of the accelerating particle update_particle_spawning_effect spawns in its first two phases: updates
 * left to live, an update counter, and a per-update offset that grows by its own step. */
typedef struct AcceleratingParticleBody {
    /* PAD: Bytes 0x00-0x01, 0x06-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad0[2];
    u16 life;
    u16 timer;
    u8 pad6[0x58 - 6];
    s32 x;
    s32 y;
    s32 z;
    s32 vx;
    s32 vy;
    s32 vz;
} AcceleratingParticleBody;
/* Body of the expanding particle update_particle_spawning_effect spawns in its second phase: updates left to
 * live and a fixed per-update offset. */
typedef struct ExpandingParticleBody {
    /* PAD: Bytes 0x00-0x01, 0x04-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad0[2];
    u16 life;
    u8 pad4[0x58 - 4];
    s32 x;
    s32 y;
    s32 z;
} ExpandingParticleBody;
void drift_and_grow_particle(ExpandingParticleBody *state, struct ObjectPosition *position, SpriteFrameState *object);
void advance_accelerating_particle(AcceleratingParticleBody *effect, struct ObjectPosition *position, SpriteFrameState *object);
void update_particle_spawning_effect(ParticleSpawningEffectBody *effect, struct ObjectPosition *position);
void update_attached_effect_motion(AttachedProjectileSpellBody *state, ObjectPosition *output_pos, SpriteFrameState *part);
extern const SpriteDirectionSteps interpolation_direction_offsets;
extern s16 moving_particle_effect_updated;

extern s32 generate_random_value(void);
#endif
