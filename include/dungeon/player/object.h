#ifndef DUNGEON_PLAYER_OBJECT_H
#define DUNGEON_PLAYER_OBJECT_H

/* Function contracts owned by src/dungeon/player/object/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "dungeon/player/object/action_state.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void accumulate_experience_award(u8 *record, u16 amount);
void begin_throw_carried_object(ActorRecord *object, ObjectPosition *unused_context, SpriteFrameState *unused_sprite, ActorRecord *actor);
s32 find_free_familiar_record_slot(void);
s32 is_dungeon_action_enabled(void);
s32 lower_entity_level(ActorRecord *body, s32 show_message);
void *register_item_object_in_free_slot(void *target, void *ptr1, void *ptr2, s16 flag);
void try_begin_put_down_carried_object(ActorRecord *state, EntityRec *target, SpriteFrameState *sprite, u32 actor_or_can);




void update_throw_carried_object(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *entity);

/* dungeon/player/object/can_entity_gain_level.c */
u32 check_entity_interaction_compatibility(void *entity, ActorRecord *other_entity);
void set_record_integer_tile_center(ObjectPosition *record, s32 tile_x, s32 tile_y);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s32 raise_entity_level(ActorRecord *actor, s32 show_message);

void distribute_experience_and_report_gains(EntityRec *entity);

struct Entity;
s32 can_entity_gain_level(void *entity);
void mark_owned_linked_actor_actions(struct Entity *owner_entity);

void * detach_record_and_update_slot_state(void *record);


void update_lift_object(PlayerRecord *effect_state, void *saved_effect_id, SpriteFrameState *animation, PlayerRecord *owner);

#endif
