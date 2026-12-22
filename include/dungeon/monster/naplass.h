#ifndef DUNGEON_MONSTER_NAPLASS_H
#define DUNGEON_MONSTER_NAPLASS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* The move action installs the homing callback at 0x80173EC0 on these particles. */
typedef struct NaplassHomingParticleBody {
    u8 pad_00[0xC];
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad_12[0x36];
    u16 frames_left;
    u8 pad_4A[2];
    s16 phase;
} NaplassHomingParticleBody;

void update_shrinking_homing_effect(NaplassHomingParticleBody *effect, ObjectPosition *position, SpriteFrameState *transform);
void advance_move_action_particles(ActorRecord *action, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 naplass_slot_f_direction_frames[];
extern u8 naplass_slot_f_sleep_direction_frames[];
extern u8 naplass_wake_mid_direction_frames[];
extern u8 naplass_wake_finish_direction_frames[];
extern u8 naplass_wake_effect_direction_frames[];

extern u8 naplass_frame_set_4[8];
void naplass_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void naplass_slot_f_action_callback(ActorRecord *body, ObjectPosition *position,
                                    SpriteFrameState *sprite, ActorRecord *actor);

void D_80173EC0(NaplassHomingParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

void advance_naplass_sleep_and_wake_sequence(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor_state);
void start_naplass_status_action(ActorRecord *action_state, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor);

#endif
