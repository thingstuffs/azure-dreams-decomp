#ifndef DUNGEON_OVL_7F469800_P07_H
#define DUNGEON_OVL_7F469800_P07_H
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"









#define func_80171BEC_returning create_tracked_attachment_sprite



#include "records/Rec_func_800AA258_arg2.h"
#include "shared/entity.h"















extern s32 get_entity_effect_value(ActorRecord *entry, s32 effect_id);
extern s32 func_80042900(ActorRecord *entry, s32 effect_id);
extern void func_80042B68(ActorRecord *owner, s8 match_type);
extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
extern s32 generate_random_value(void);
extern void update_actor_status_and_mp(ActorRecord *);
extern void begin_pushed_actor_move(ActorRecord *state_in, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor_in);
extern s32 begin_ready_actor_directional_action(ActorRecord *, ObjectPosition *, SpriteFrameState *, u8 *);
extern void begin_actor_move_to_target_facing(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
extern void create_tracked_attachment_sprite();
extern s32 update_actor_transform_from_parent(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);

#include "dungeon/monster/troll_frames.h"


extern u8 troll_kind13_recovery_frames[];
extern u8 troll_kind14_recovery_frames[];
extern u8 troll_kind15_recovery_frames[];
extern u8 troll_stored_path_frames[];
extern u8 troll_frame_set[];
extern u8 troll_frame_set_4[];



void update_actor_activity_state(ActorRecord *task, ObjectPosition *task_id, SpriteFrameState *sprite_in, ActorRecord *actor_in);
void update_actor_action_animation_state(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *animation, ActorRecord *actor);
void update_directional_action_display(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *display_arg, ActorRecord *state_arg);
#include "dungeon/monster/troll.h"
#endif
