#ifndef DUNGEON_LEVEL_FLOOR_TRAP_PLACEMENT_AND_EFFECTS_H
#define DUNGEON_LEVEL_FLOOR_TRAP_PLACEMENT_AND_EFFECTS_H
/* Target action dispatch shared declarations. */

#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/level/floor_object_positions.h"
#include "dungeon/level.h"
#include "dungeon/level/trap_always_works.h"


struct ActorRecord;
/* One floor trap effect: the actor on the trap, the floor object's slot index and
 * the same index in the high half (run_floor_trap_effect).
 * Handlers that read only the actor declare a prefix of this list. */
typedef s32 (*D_800DF2A8_fn)(struct ActorRecord *actor, s16 slot_index, s32 slot_bits);




#include "dungeon/actor/status.h"
struct ActorRecord;
extern const u8 confusion_cleared_text[];
extern D_800DF2A8_fn floor_trap_effect_handlers[];

#include "dungeon/level/floor_object_sprite_sources.h"

s32 apply_speed_status_to_target(ActorRecord *target);
s32 clear_confusion_status(ActorRecord *actor);

#endif
