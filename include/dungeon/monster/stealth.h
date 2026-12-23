#ifndef DUNGEON_MONSTER_STEALTH_H
#define DUNGEON_MONSTER_STEALTH_H

#include "common.h"
#include "dungeon/actor/callback.h"
#include "shared/entity.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
void stealth_behavior_entry(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 stealth_attack_direction_frames[];
extern u8 stealth_defeat_direction_frames[];
extern u8 stealth_disappear_direction_frames[9];
void update_entity_callbacks_and_floor(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
extern u8 stealth_sleep_direction_frames[];

extern ActorActionHandler stealth_callbacks[];

void *spawn_stealth_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

void *spawn_stealth_slot_g(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);

/* Linked copy of update_entity_callbacks_and_floor. */

void begin_stealth_disappear(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *part, ActorRecord *actor);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum StealthState {
    STEALTH_STATE_DISAPPEAR = 0x17, /* fade out and stay unseen until the floor shows its monsters; reveals nothing itself */
};

#endif
