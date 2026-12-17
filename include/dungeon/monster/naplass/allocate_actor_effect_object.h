#ifndef DUNGEON_OVL_F7D070_P01_H
#define DUNGEON_OVL_F7D070_P01_H
#include "dungeon/monster/naplass_frames.h"
#include "dungeon/monster/action_continuations.h"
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



   /* obj in func_80170870 */


   /* part_a in func_80170870 */





extern s32 generate_random_value(void);
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void D_80170A3C(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void * allocate_actor_effect_object(s16 kind_flags, s16 x, s16 y, s16 part_value);
#endif
