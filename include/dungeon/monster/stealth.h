#ifndef DUNGEON_MONSTER_STEALTH_H
#define DUNGEON_MONSTER_STEALTH_H

#include "common.h"
#include "dungeon/actor/callback.h"
#include "shared/entity.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
void stealth_behavior_entry(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 stealth_attack_direction_frames[];
extern u8 stealth_defeat_direction_frames[];
extern u8 stealth_fade_out_direction_frames[9];
void update_entity_callbacks_and_floor(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
extern u8 stealth_sleep_direction_frames[];

extern ActorActionHandler stealth_callbacks[];

void *spawn_stealth_slot_a(s16 spawn_flags, s16 attr_a, s16 attr_b, s16 attr_c);

void *spawn_stealth_slot_g(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);

/* Linked copy of update_entity_callbacks_and_floor. */
void D_8014CA8C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);

void start_actor_reaction_step(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *part, ActorRecord *actor);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum StealthState {
    STEALTH_STATE_TURN_INVISIBLE = 0x17, /* fade until invisible */
};

#endif
