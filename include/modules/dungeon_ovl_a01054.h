#ifndef DUNGEON_OVL_A01054_H
#define DUNGEON_OVL_A01054_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
struct ObjectNodeHeader;

   /* obj in func_80158854 */

   /* part_a in func_80158854 */

   /* part_b in func_80158854 */

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
extern ObjectNodeHeader *func_8003FD64(s32 flags, ObjectNodeHeader **list_head);
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites a0. */
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 value);
extern u8 D_80158A28[];
void dragon_slot_c_action_callback(ActorRecord *body, ObjectPosition *position,
                                   struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 dragon_slot_c_direction_frames[];
extern u8 dragon_slot_c_sleep_direction_frames[];

/* Create an object, configure its parts and mode flags, and return its work area. */

void *func_80158854(s16 mode_flags, s16 attribute_24, s16 attribute_25, s16 attribute_0a);
#endif
