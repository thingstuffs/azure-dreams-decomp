#ifndef DUNGEON_MONSTER_KILLER_H
#define DUNGEON_MONSTER_KILLER_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 killer_direction_frames[];




void advance_killer_attack_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor);



void advance_killer_jump_attack(ActorRecord *body, ObjectPosition *motion_data, SpriteFrameState *sprite, ActorRecord *entity_data);

/* Functions and data declared for other files. */
void *spawn_killer(s16 flags, s32 kind_id, s32 variant, s32 spawn_value);
void *spawn_killer_slot_b(s16 spawn_flags, s32 grid_x, s32 grid_y, s16 part_value);
void *spawn_killer_slot_c(s16 init_flags, s32 pos_x, s32 pos_y, s16 init_value);
void *spawn_killer_slot_d(s16 setup_bits, s32 grid_x, s32 grid_y, s16 placement_value);
void *spawn_killer_slot_f(s16 kind_flags, s32 part_value_24, s32 part_value_25, s16 part_value_0a);
void update_dungeon_entity_action_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_killer_attack_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_killer_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
s32 validate_direction_and_initialize_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void D_80152A7C(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void D_8015EA7C(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void D_8016AA7C(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

extern u8 dungeon_killer_psyched_up_tail_message[];
extern u8 dungeon_killer_true_power_tail_message[];
extern u8 killer_attack_direction_frames[];
extern u8 killer_defeat_direction_frames[];
extern u8 killer_hop_direction_frames[];
extern u8 killer_item_use_direction_frames[];
extern u8 killer_jump_attack_leap_direction_frames[];
extern u8 killer_jump_attack_recover_direction_frames[];
extern u8 killer_jump_attack_strike_direction_frames[];
extern u8 killer_landing_direction_frames[];
extern u8 killer_hurt_direction_frames[];
extern u8 killer_spell_direction_frames[];

void D_80170A7C(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void *spawn_killer_slot_a(s16 flags, s32 kind_id, s32 variant, s32 spawn_value);
void *spawn_killer_slot_e(s16 flags, s32 kind_id, s32 variant, s32 spawn_value);

void update_the_entity_action_facing_direction_animation_dungeon_state(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum KillerState {
    KILLER_STATE_JUMP_ATTACK = 0x17, /* jump attack */
};

#endif
