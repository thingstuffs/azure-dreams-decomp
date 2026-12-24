#include "common.h"
#include "dungeon/monster/volcano.h"

/* A separate listing of the entry pointer to spawn_mode_dependent_112_object; the real entry is provided by another file. */
struct ActorRecord *(*const D_80170800)(s16,s16,s16,s16)=spawn_mode_dependent_112_object;
