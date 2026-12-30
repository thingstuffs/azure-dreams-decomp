#ifndef DUNGEON_MONSTER_STEALTH_H
#define DUNGEON_MONSTER_STEALTH_H

#include "common.h"
#include "dungeon/actor/callback.h"
#include "shared/entity.h"

#include "dungeon/monster/turn_dispatch.h"

extern u8 stealth_attack_direction_frames[];
extern u8 stealth_defeat_direction_frames[];
extern u8 stealth_disappear_direction_frames[9];
void update_stealth_motion_and_facing(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
extern u8 stealth_sleep_direction_frames[];

extern ActorActionHandler stealth_callbacks[];

struct ActorRecord *spawn_stealth_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

struct ActorRecord *spawn_stealth(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

void begin_stealth_disappear(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *sprite,
                             ActorRecord *actor);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define STEALTH_STATE_DISAPPEAR 0x17 /* fade out and stay unseen until the floor shows its monsters; reveals nothing itself */

#endif
