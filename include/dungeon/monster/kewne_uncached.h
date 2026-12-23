#ifndef DUNGEON_MONSTER_KEWNE_UNCACHED_H
#define DUNGEON_MONSTER_KEWNE_UNCACHED_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



struct ObjectNodeHeader;
void func_801753DC(struct ObjectNodeHeader *source, s16 *source_facing);

void update_jump_movement_and_landing(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_staged_movement_height_and_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void advance_kewne_uncached_leap_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void dispatch_kewne_uncached_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

extern u8 kewne_uncached_slot_a_reset_direction_frames[];
extern u8 kewne_uncached_slot_f_reset_direction_frames[];

extern u8 kewne_uncached_ellipse_attack_rise_direction_frames[8];
extern u8 kewne_uncached_ellipse_attack_strike_direction_frames[8];
extern u8 kewne_uncached_leap_attack_direction_frames[];
extern u8 kewne_uncached_trail_attack_leap_direction_frames[];
extern u8 kewne_uncached_trail_attack_recover_direction_frames[];
extern u8 kewne_uncached_trail_attack_strike_direction_frames[];
extern u8 kewne_uncached_slot_a_hurt_direction_frames[];
extern u8 kewne_uncached_slot_a_idle_direction_frames[];
extern u8 kewne_uncached_slot_a_sleep_direction_frames[];
extern u8 kewne_uncached_slot_a_spell_direction_frames[];
extern u8 kewne_uncached_slot_a_turn_direction_frames[];
void kewne_uncached_slot_b_action_resume_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 kewne_uncached_slot_b_hurt_direction_frames[];
extern u8 kewne_uncached_slot_b_reset_direction_frames[];
extern u8 kewne_uncached_slot_b_sleep_direction_frames[];
extern u8 kewne_uncached_slot_b_spell_direction_frames[];
extern u8 kewne_uncached_slot_b_turn_direction_frames[];
extern u8 kewne_uncached_slot_c_hurt_direction_frames[];
extern u8 kewne_uncached_slot_c_reset_direction_frames[];
extern u8 kewne_uncached_slot_c_sleep_direction_frames[];
extern u8 kewne_uncached_slot_c_spell_direction_frames[];
extern u8 kewne_uncached_slot_c_turn_direction_frames[];
void kewne_uncached_slot_d_action_resume_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 kewne_uncached_slot_d_hurt_direction_frames[];
extern u8 kewne_uncached_slot_d_reset_direction_frames[];
extern u8 kewne_uncached_slot_d_sleep_direction_frames[];
extern u8 kewne_uncached_slot_d_spell_direction_frames[];
extern u8 kewne_uncached_slot_d_turn_direction_frames[];
void kewne_uncached_slot_e_action_resume_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 kewne_uncached_slot_e_hurt_direction_frames[];
extern u8 kewne_uncached_slot_e_reset_direction_frames[];
extern u8 kewne_uncached_slot_e_sleep_direction_frames[];
extern u8 kewne_uncached_slot_e_spell_direction_frames[];
extern u8 kewne_uncached_slot_e_turn_direction_frames[];
extern u8 kewne_uncached_slot_f_hurt_direction_frames[];
extern u8 kewne_uncached_slot_f_idle_direction_frames[];
extern u8 kewne_uncached_slot_f_sleep_direction_frames[];
extern u8 kewne_uncached_slot_f_spell_direction_frames[];
extern u8 kewne_uncached_slot_f_turn_direction_frames[];

void update_actor_animation_and_dispatch_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_animation_and_dungeon_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_kewne_uncached_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 kewne_uncached_turn_direction_frames[];
extern u8 kewne_uncached_hurt_direction_frames[];
extern u8 kewne_uncached_sleep_direction_frames[];
extern u8 kewne_uncached_spell_direction_frames[];
extern u8 kewne_uncached_turn_direction_frames[];

void func_801550A8(ActorRecord *controller, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);

void func_8016F078(void *, void *, void *, void *);
void func_8015D078(void *, void *, void *, void *);
void func_80154510(void *motion, ObjectPosition *unused, SpriteFrameState *actor, void *path_state);
void func_801546C8(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
s16 func_80154E10(ActorRecord *action_state, ObjectPosition *action_param, SpriteFrameState *visual_data, ActorRecord *actor);
s16 func_801551CC(void *, void *, void *, void *);
void func_80157078(void *, void *, void *, void *);
void func_80169078(void *, void *, void *, void *);
void func_80163078(void *, void *, void *, void *);

extern u8 kewne_uncached_frame_set_1[16];

#endif
