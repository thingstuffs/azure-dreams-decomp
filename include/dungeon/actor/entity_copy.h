#ifndef DUNGEON_ACTOR_ENTITY_COPY_H
#define DUNGEON_ACTOR_ENTITY_COPY_H

#include "common.h"

/* Recall and deployment copy the 0x8C-byte prefix in eight blocks and a tail. */
typedef struct EntityCopyBlock {
    s32 words[4];
} EntityCopyBlock;

typedef struct EntityCopyTail {
    s32 words[3];
} EntityCopyTail;

typedef struct EntityCopy {
    EntityCopyBlock blocks[8];
    EntityCopyTail tail;
} EntityCopy;

#endif
