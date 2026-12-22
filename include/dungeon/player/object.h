#ifndef DUNGEON_PLAYER_OBJECT_H
#define DUNGEON_PLAYER_OBJECT_H

/* Function contracts owned by src/dungeon/player/object/ (decision 74; maintained by tools/headers). */
#include "dungeon/player/object/experience.h"
#include "common.h"
#include "dungeon/player/object/action_state.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void begin_throw_carried_object(ActorRecord *object, ObjectPosition *unused_context, SpriteFrameState *unused_sprite, ActorRecord *actor);
void clear_counted_action(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
s32 find_free_familiar_record_slot(void);
void *register_item_object_in_free_slot(void *target, void *ptr1, void *ptr2, s16 flag);
void try_begin_put_down_carried_object(ActorRecord *state, ObjectPosition *target, SpriteFrameState *sprite, ActorRecord *actor);




void update_throw_carried_object(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *entity);

/* dungeon/player/object/can_entity_gain_level.c */
u32 check_entity_interaction_compatibility(ActorRecord *entity, ActorRecord *other_entity);
#include "dungeon/player/object/set_record_integer_tile_center_api.h"

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */


void mark_owned_linked_actor_actions(struct ActorRecord *owner_entity);

void * detach_record_and_update_slot_state(ActorRecord *record);


void update_lift_object(PlayerRecord *effect_state, void *saved_effect_id, SpriteFrameState *animation, PlayerRecord *owner);
s32 try_begin_lift_object(PlayerRecord *action, ObjectPosition *unused, SpriteFrameState *position, ActorRecord *actor);

extern u8 dungeon_item_registered_into_bag_tail_message[];
extern u8 dungeon_lift_floor_forbidden_tail_message[];
extern u8 dungeon_lift_object_dislike_tail_message[];
extern u8 dungeon_lift_object_too_heavy_tail_message[];
s32 distribute_experience_awards(ActorRecord *source);

#endif
