#ifndef DUNGEON_MONSTER_MANOEVA_LINKED_ENTITY_STATE_G00259_H
#define DUNGEON_MONSTER_MANOEVA_LINKED_ENTITY_STATE_G00259_H
#include "dungeon/player/object.h"
#include "engine/entity.h"

struct ObjectNodeHeader;
/* Transfers state between linked objects and initializes or resets Manoeva's action state. */

#include "common.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"

extern void copy_entity_record(void *, void *);
extern u8 *find_monster_entry_by_type_and_id(s32, s32); /* Unprototyped: this call retains its local argument widths */

#include "dungeon/player/object/action_state.h"
#include "shared/sprite_frame_state.h"
extern u8 manoeva_action_23_direction_frames[16];

/* Functions defined in this file. */
#include "dungeon/monster/manoeva.h"
void reset_linked_entity_state(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
