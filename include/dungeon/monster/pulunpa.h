#ifndef DUNGEON_MONSTER_PULUNPA_H
#define DUNGEON_MONSTER_PULUNPA_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 pulunpa_direction_frames[];








void advance_directional_action_and_reset(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *anim, ActorRecord *actor);



void animate_hop_to_actor_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void finish_pulunpa_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_pulunpa_floor_trap_check(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void display_record_name_message(ActorRecord *actor);
void display_actor_message(ActorRecord *source);

void choose_heading_and_advance_actor(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_selected_item_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_pulunpa_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_pulunpa_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *creature);

void *spawn_pulunpa_in_slot_g(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);

extern u8 pulunpa_move_direction_frames[];

extern s8 dungeon_pulunpa_collar_jack_attack_message[9];
extern u8 dungeon_pulunpa_collar_took_over_tail_message[9];
void update_monster_facing_and_ground(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void pulunpa_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void pulunpa_variant_action_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);


s32 select_nearby_target_and_start_action(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
s16 select_pulunpa_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 action_override);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum PulunpaState {
    PULUNPA_STATE_REPLACE_FAMILIAR = 0x17, /* send a familiar of the player away and take its side */
};

#endif
