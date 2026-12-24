#ifndef DUNGEON_MONSTER_GRINEUT_PATH_MOTION_H
#define DUNGEON_MONSTER_GRINEUT_PATH_MOTION_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void begin_monster_path_step_or_hop(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* Linked copy of begin_monster_path_step_or_hop. */
void func_80174924(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif
