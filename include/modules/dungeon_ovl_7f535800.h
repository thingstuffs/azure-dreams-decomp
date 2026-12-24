#ifndef DUNGEON_OVL_7F535800_H
#define DUNGEON_OVL_7F535800_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/status.h"
struct ObjectNodeHeader;

void clown_object_callback_2(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 clown_slot_c_direction_frames[];
extern u8 clown_slot_c_sleep_direction_frames[];

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);

/* Allocates an object and initializes its state and attached data. */

struct ActorRecord;
struct ActorRecord *spawn_clown_slot_c(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
