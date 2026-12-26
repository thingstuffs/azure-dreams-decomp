#include "common.h"
#include "dungeon/monster/volcano.h"

/* A separate listing of the entry pointer to spawn_volcano_slot_g; the real entry is provided by another file. */
struct ActorRecord *(*const D_80170800)(s16,s16,s16,s16)=spawn_volcano_slot_g;
