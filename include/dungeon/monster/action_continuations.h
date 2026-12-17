#ifndef DUNGEON_MONSTER_ACTION_CONTINUATIONS_H
#define DUNGEON_MONSTER_ACTION_CONTINUATIONS_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Installed in the actor action slot when a movement or spell finishes. */
void dreamin_action_continuation_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void killer_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void naplass_action_continuation_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void viper_action_continuation_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 naplass_frame_set_1[0x10];

#endif
