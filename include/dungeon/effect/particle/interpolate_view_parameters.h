#ifndef DUNGEON_OVL_18E8800_H
#define DUNGEON_OVL_18E8800_H
struct ActorRecord;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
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
typedef union B31_818C8FD0_OffsetTable {
    struct { s16 x; u16 y; } pairs[8];
    u8 value[32];
} B31_818C8FD0_OffsetTable;
/* Body of the accelerating particle update_particle_spawning_effect spawns in its first two phases: updates
 * left to live, an update counter, and a per-update offset that grows by its own step. */
typedef struct AcceleratingParticleBody {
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
    u8 pad0[2];
    u16 life;
    u8 pad4[0x58 - 4];
    s32 x;
    s32 y;
    s32 z;
} ExpandingParticleBody;
void interpolate_view_parameters(ExpandingParticleBody *state, struct ObjectPosition *position, SpriteFrameState *object);
void advance_accelerating_particle(AcceleratingParticleBody *effect, struct ObjectPosition *position, SpriteFrameState *object);
void update_particle_spawning_effect(ParticleSpawningEffectBody *effect, struct ObjectPosition *position);
void update_attached_effect_motion(AttachedProjectileSpellBody *state, ObjectPosition *output_pos, SpriteFrameState *part);
extern const B31_818C8FD0_OffsetTable interpolation_direction_offsets;
extern s16 moving_particle_effect_updated;
        /* extern */
extern s32 generate_random_value(void); /* extern */
extern struct SpriteAttachmentEntry *get_sprite_attachment_vector(void *, void *, void *, s16);
extern void *func_8003DF74(void *, void *, void *, s32);
#endif
