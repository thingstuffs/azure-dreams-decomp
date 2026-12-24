#ifndef DUNGEON_MONSTER_DRAGON_DISPLAY_ORIENTATION_H
#define DUNGEON_MONSTER_DRAGON_DISPLAY_ORIENTATION_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void begin_monster_hop_to_tile(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite, struct ActorRecord *actor);

#endif
