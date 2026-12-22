#ifndef DUNGEON_MONSTER_BLUME_H
#define DUNGEON_MONSTER_BLUME_H

#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/sprite_part_command.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
/* Eight interleaved particle velocity adjustments selected by facing. */
extern const SignedPair16 blume_slot_g_direction_steps[8];

extern u8 blume_direction_frames[];
extern u8 blume_direction_frames_2[];



typedef struct DirectionalParticlesAndResetActorBody {
    /* PAD: Bytes 0x00-0x95, 0x9A, 0x9C-0x9D, 0xA0-0xA3 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    u16 lifetime;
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
    u16 ticks_left;
    u16 tick_count;
    u8 pad_28[0x38];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} GrowingCollidingEffectBody;

void update_damped_height_effect(DirectionalParticlesAndResetActorBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_growing_colliding_effect(GrowingCollidingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* Callback entry points. */
struct BlumeFadingMotionBody;
void update_fading_motion_effect(struct BlumeFadingMotionBody *effect, ObjectPosition *transform, SpriteFrameState *sprite);

void advance_actor_staged_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor);

void project_sprite_entries_to_quads(struct BlumeFadingMotionBody *effect, struct ObjectPosition *position, struct SpriteFrameState *sprite, s16 depth_bias);

void cast_blume_targeted_spell(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *action_sprite, ActorRecord *actor_body);
void begin_actor_directional_target_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void *spawn_blume_actor(s16 spawn_flags, s16 attr_a, s16 attr_b, s32 attr_c);
void dispatch_blume_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void resume_blume_actions_after_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void resume_blume_actions_after_spinning_fall(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void resume_blume_actions_after_fade_in(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite);

void resume_blume_actions_after_terrain_interpolation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);


extern u8 blume_hop_direction_frames[];
extern u8 blume_landing_direction_frames[];
extern u8 blume_particle_frames[];
extern SpritePartTexture blume_spell_effect_commands;
extern u8 blume_strike_direction_frames[];
extern u8 blume_hurt_direction_frames[];
extern u8 blume_spell_direction_frames[];
extern u8 blume_wait_direction_frames[];

s32 D_80170FD8(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_80171A18(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum BlumeState {
    BLUME_STATE_BRAINWASH = 0x17, /* particles that can brainwash the target */
};

#endif
