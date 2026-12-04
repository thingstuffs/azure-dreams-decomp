#ifndef DUNGEON_ACTOR_CALLBACKS_API_H
#define DUNGEON_ACTOR_CALLBACKS_API_H
#include "common.h"

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ObjectPosition;
void update_falling_motion(void *owner, void *actor, struct ObjectPosition *motion, s32 callback_arg);

#endif
