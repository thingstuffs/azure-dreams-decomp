#ifndef DUNGEON_MONSTER_NAPLASS_H
#define DUNGEON_MONSTER_NAPLASS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* The move action installs the homing callback at 0x80173EC0 on these particles. */
typedef struct NaplassHomingParticleBody {
    /* PAD: Bytes 0x00-0x0B, 0x12-0x47, 0x4A-0x4B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0xC];
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad_12[0x36];
    s16 frames_left;
    u8 pad_4A[2];
    s16 phase;
} NaplassHomingParticleBody;

void update_shrinking_homing_effect(NaplassHomingParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void advance_move_action_particles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 naplass_slot_f_direction_frames[];
extern u8 naplass_slot_f_sleep_direction_frames[];
extern u8 naplass_wake_mid_direction_frames[];
extern u8 naplass_wake_finish_direction_frames[];
extern u8 naplass_wake_effect_direction_frames[];

extern u8 naplass_frame_set_4[8];
void naplass_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
#include "dungeon/monster/turn_dispatch.h"


void update_naplass_sleep(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor_state);
void begin_naplass_sleep(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_state_flags of this monster. */
#define NAPLASS_HIT_ASLEEP 0x8000 /* attacked in its sleep: it wakes and turns to the attacker */

#endif
