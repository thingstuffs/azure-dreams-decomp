#ifndef DUNGEON_MONSTER_KILLER_H
#define DUNGEON_MONSTER_KILLER_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Killer's default directional frames at spawn and on return to idle. */
extern u8 killer_direction_frames[];

void update_killer_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_killer_get_serious(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

struct ActorRecord *spawn_killer(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void begin_killer_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_killer_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_killer_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 dungeon_killer_psyched_up_tail_message[];
extern u8 dungeon_killer_true_power_tail_message[];
extern u8 killer_attack_direction_frames[];
extern u8 killer_defeat_direction_frames[];
extern u8 killer_hop_direction_frames[];
extern u8 killer_spell_effect_direction_frames[];
extern u8 killer_get_serious_leap_direction_frames[];
extern u8 killer_get_serious_recover_direction_frames[];
extern u8 killer_get_serious_strike_direction_frames[];
extern u8 killer_landing_direction_frames[];
extern u8 killer_hurt_direction_frames[];
extern u8 killer_spell_direction_frames[];

/* ActorRecord.action_state_flags of this monster. */
enum KillerStateFlags {
    KILLER_AFTERIMAGE_MADE = 0x2000, /* an afterimage of the sprite was tried for the spell that is still waiting */
    KILLER_WAS_ANGRY = 0x4000, /* ACTOR_ANGRY before KILLER_STATE_GET_SERIOUS, restored after it */
    KILLER_GET_SERIOUS_CHOSEN = 0x8000, /* the next attack is KILLER_STATE_GET_SERIOUS */
};

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define KILLER_STATE_GET_SERIOUS 0x17 /* leap and strike the actor ahead, with luck 0xFF, which makes a critical hit certain only when it is angry */
void update_carried_killer(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *,
                           struct ActorRecord *);

#endif
