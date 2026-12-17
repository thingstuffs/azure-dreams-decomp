#ifndef DUNGEON_MONSTER_NOISE_BEHAVIOR_H
#define DUNGEON_MONSTER_NOISE_BEHAVIOR_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void update_noise_behavior(struct ActorRecord *motion, struct ObjectPosition *render_ctx,
                           struct SpriteFrameState *map_entity, struct ActorRecord *actor);

#endif
