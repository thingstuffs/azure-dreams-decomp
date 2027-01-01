#ifndef DUNGEON_MONSTER_BLUME_H
#define DUNGEON_MONSTER_BLUME_H

#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/sprite_part_command.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */

extern u8 blume_direction_frames[];
extern u8 blume_sleep_direction_frames[];

enum BlumeGroundContact {
    BLUME_AIRBORNE = 0,
    BLUME_GROUND_HIT = 1,
};

typedef struct DirectionalParticlesAndResetActorBody {
    /* PAD: Bytes 0x00-0x95, 0x9A, 0x9C-0x9D, 0xA0-0xA3 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    s16 lifetime;
    u16 hit_state;
    u8 pad_9A[1];
    u8 spawn_state;
    u8 pad_9C[2];
    u16 tick_count;
    u8 pad_A0[4];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_z;
} DirectionalParticlesAndResetActorBody;

typedef struct GrowingCollidingEffectBody {
    s16 phase;
    u8 pad_02[0x18];
    s16 phase_latch;
    u8 pad_1C[0x8];
    s16 ticks_left;
    s16 animation_ticks_or_fade_duration; /* updates in flight, for the animation; then the 20 ticks of the fade */
    u8 pad_28[0x38];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} GrowingCollidingEffectBody;

/* GrowingCollidingEffectBody.phase selects how a Blume particle moves and fades. */
enum BlumeParticlePhase {
    BLUME_PARTICLE_MOVE = 0, /* Move and grow until the particle reaches the ground or its timer runs out */
    BLUME_PARTICLE_FADE = 1, /* Stop horizontal motion and fade the red and green channels before removal */
};

void update_blume_brainwash_particle(DirectionalParticlesAndResetActorBody *body, ObjectPosition *position,
                                     SpriteFrameState *sprite);
void update_growing_colliding_effect(GrowingCollidingEffectBody *effect, ObjectPosition *position,
                                     SpriteFrameState *sprite);

/* Callback entry points. */
struct BlumeFadingMotionBody;
void update_fading_motion_effect(struct BlumeFadingMotionBody *effect, ObjectPosition *position,
                                 SpriteFrameState *sprite);

void update_blume_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void project_sprite_entries_to_quads(struct BlumeFadingMotionBody *effect, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite, s16 depth_bias);

void update_blume_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *action_sprite,
                             ActorRecord *actor_body);
void begin_blume_brainwash(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
struct ActorRecord *spawn_blume(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#include "dungeon/monster/turn_dispatch.h"

void update_blume_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_blume_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_blume_fade_in(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

void settle_blume_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

extern u8 blume_hop_direction_frames[];
extern u8 blume_landing_direction_frames[];
extern u8 blume_particle_frames[];
extern SpritePartTexture blume_spell_effect_commands;
extern u8 blume_strike_direction_frames[];
extern u8 blume_hurt_direction_frames[];
extern u8 blume_spell_direction_frames[];
extern u8 blume_reset_direction_frames[];

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define BLUME_STATE_BRAINWASH 0x17 /* particles that can brainwash the target */

#endif
