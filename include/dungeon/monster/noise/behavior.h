#ifndef DUNGEON_MONSTER_NOISE_BEHAVIOR_H
#define DUNGEON_MONSTER_NOISE_BEHAVIOR_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void update_noise_behavior(struct ActorRecord *body, struct ObjectPosition *position,
                           struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum NoiseState {
    NOISE_STATE_BIND_COPY = 0x17, /* send a copy of the sprite that can bind the target */
};

#endif
