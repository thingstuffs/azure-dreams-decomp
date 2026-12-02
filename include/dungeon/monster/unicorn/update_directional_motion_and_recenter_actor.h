#ifndef DUNGEON_OVL_7F511800_P03_H
#define DUNGEON_OVL_7F511800_P03_H
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "shared/entity.h"

struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80082E80.h"


   /* arg0 in func_8017314C */





#include "shared/object_flags.h"
#include "shared/actor_action.h"




extern void unlink_entity_node(void *);
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
#include "dungeon/monster/unicorn.h"
extern u8 unicorn_defeat_direction_frames;
void update_directional_motion_and_recenter_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void fade_and_remove_entity_sprite(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
#endif
