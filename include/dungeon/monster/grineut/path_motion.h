#ifndef DUNGEON_MONSTER_GRINEUT_PATH_MOTION_H
#define DUNGEON_MONSTER_GRINEUT_PATH_MOTION_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void advance_grineut_stored_path(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* Linked copy of advance_grineut_stored_path. */
void func_80174924(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif
