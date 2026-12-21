#ifndef DUNGEON_OVL_9EF054_H
#define DUNGEON_OVL_9EF054_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
struct ObjectNodeHeader;


   /* obj in func_8016A854 */

   /* work in func_8016A854 */

   /* part_a in func_8016A854 */


extern s32 generate_random_value(void);
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void D_8016AA28(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void dragon_slot_f_action_callback(ActorRecord *body, ObjectPosition *position,
                                   struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 dragon_slot_f_direction_frames[];
extern u8 dragon_slot_f_sleep_direction_frames[];

/* Allocates an actor object and initializes its parts and flags for the requested kind. */

void *spawn_dragon_slot_f(s16 kind_flags, s16 byte_24, s16 byte_25, s16 value_0a);
#endif
