#ifndef DUNGEON_MONSTER_NAPLASS_H
#define DUNGEON_MONSTER_NAPLASS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Naplass's spell cast installs update_shrinking_homing_effect at 0x80173EC0 to shrink these particles as they move
 * toward the casting sprite's attachment point. */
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

/* NaplassHomingParticleBody.phase selects the particle update. */
enum NaplassHomingParticlePhase {
    NAPLASS_PARTICLE_SHRINK = 0, /* Shrink the homing sprite until its countdown expires */
    NAPLASS_PARTICLE_REMOVE = 1, /* Mark the spent particle for removal on the next update */
};

void update_shrinking_homing_effect(NaplassHomingParticleBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite);
void update_naplass_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

extern u8 naplass_wake_mid_direction_frames[];
extern u8 naplass_wake_finish_direction_frames[];
extern u8 naplass_wake_effect_direction_frames[];

extern u8 naplass_sleep_start_direction_frames[8];
#include "dungeon/monster/turn_dispatch.h"

void update_sleeping_naplass(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_naplass_sleep(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                         ActorRecord *actor);

/* ActorRecord.action_state_flags of this monster. */
#define NAPLASS_HIT_ASLEEP 0x8000 /* attacked in its sleep: it wakes and turns to the attacker */

struct ActorRecord *spawn_naplass(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
