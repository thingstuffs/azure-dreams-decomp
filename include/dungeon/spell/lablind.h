#ifndef DUNGEON_SPELL_LABLIND_H
#define DUNGEON_SPELL_LABLIND_H
#include "engine/graphics.h"
struct ActorRecord;
#include "dungeon/effect/sprite/directional_entries.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/object_flags.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "sdk/libc.h"
#include "dungeon/actor/state.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/system/random.h"
#include "dungeon/effect/particle.h"
struct ObjectPosition;

/* This spell follows its spawned projectile until the child requests removal. */
typedef struct AttachedProjectileSpellBody {
    /* PAD: Bytes 0x0C-0x7D, 0x80-0x81, 0x8A-0x9F, 0xA2-0xA7 keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader spell;
    u8 pad_0C[0x72];
    s16 direction;
    u8 pad_80[2];
    u16 frame_count;
    s16 timer;
    s16 end_time;
    s16 tracking_state;
    u8 pad_8A[0x16];
    u8 tile_x;
    u8 tile_y;
    u8 pad_A2[6];
    struct ObjectNodeHeader *child;
    ObjectPosition *child_position;
} AttachedProjectileSpellBody;
/* Body of the accelerating particle emit_particles_and_try_confusion spawns in its first two phases: updates
 * left to live, an update counter, and a per-update offset that grows by its own step. */
typedef struct AcceleratingParticleBody {
    /* PAD: Bytes 0x00-0x01, 0x06-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad0[2];
    s16 life;
    s16 timer;
    u8 pad6[0x58 - 6];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} AcceleratingParticleBody;
/* Body of the expanding particle emit_particles_and_try_confusion spawns in its second phase: updates left to
 * live and a fixed per-update offset. */
typedef struct ExpandingParticleBody {
    /* PAD: Bytes 0x00-0x01, 0x04-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad0[2];
    s16 life;
    u8 pad4[0x58 - 4];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
} ExpandingParticleBody;
void drift_and_grow_particle(ExpandingParticleBody *body, struct ObjectPosition *position, SpriteFrameState *sprite);
void update_accelerating_particle(AcceleratingParticleBody *effect, struct ObjectPosition *position,
                                  SpriteFrameState *sprite);
void emit_particles_and_try_confusion(DirectionalParticleChainBody *effect, struct ObjectPosition *position);
void update_lablind_spell(AttachedProjectileSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite);
extern const SpriteDirectionSteps interpolation_direction_offsets;
extern s16 moving_particle_effect_updated;

#endif
