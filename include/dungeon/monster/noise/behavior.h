#ifndef DUNGEON_MONSTER_NOISE_BEHAVIOR_H
#define DUNGEON_MONSTER_NOISE_BEHAVIOR_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void update_noise_behavior(struct ActorRecord *body, struct ObjectPosition *position,
                           struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum NoiseState {
    NOISE_STATE_PLAY_FLUTE = 0x17, /* send an effect sprite to the actor ahead and try to bind its magic */
};
struct ActorRecord *spawn_noise(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
