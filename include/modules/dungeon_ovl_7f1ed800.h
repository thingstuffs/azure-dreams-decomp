#ifndef DUNGEON_OVL_7F1ED800_H
#define DUNGEON_OVL_7F1ED800_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
struct R03_80170A28_S_80170A28_2;
struct ObjectNodeHeader;

   /* work in func_80158894 */

   /* part_a in func_80158894 */

   /* part_b in func_80158894 */

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
extern ObjectNodeHeader *func_8003FD64(s32 flags, ObjectNodeHeader **list_head);
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites a0. */
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 value);

#endif
