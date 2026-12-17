#ifndef DUNGEON_OVL_BB1054_H
#define DUNGEON_OVL_BB1054_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
struct ObjectNodeHeader;


   /* work in func_8014C854 */

   /* part_a in func_8014C854 */

   /* part_b in func_8014C854 */

extern s32 generate_random_value(void);
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void D_8014CA30(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_8014CE5C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
extern u8 battnel_slot_a_direction_frames[];
extern u8 battnel_slot_a_sleep_direction_frames[];

void *spawn_battnel_slot_a(s16 flags, s16 value_24, s16 value_25, s16 value_0A);
#endif
