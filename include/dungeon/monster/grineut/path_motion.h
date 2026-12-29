#ifndef DUNGEON_MONSTER_GRINEUT_PATH_MOTION_H
#define DUNGEON_MONSTER_GRINEUT_PATH_MOTION_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;


/* Linked copy of begin_monster_path_step_or_hop. */
void func_80174924(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif
