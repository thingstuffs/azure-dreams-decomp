#ifndef DUNGEON_OVL_7F535800_H
#define DUNGEON_OVL_7F535800_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
struct ObjectNodeHeader;

void clown_object_callback_2(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_80159014(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 clown_slot_c_direction_frames[];
extern u8 clown_slot_c_sleep_direction_frames[];

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
extern ObjectNodeHeader *func_8003FD64(s32 flags, ObjectNodeHeader **list_head);
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 value);
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites a0. */

/* Allocates an object and initializes its state and attached data. */

void *spawn_clown_slot_c(s16 init_flags, s16 pos_x, s16 pos_y, s16 init_value);
#endif
