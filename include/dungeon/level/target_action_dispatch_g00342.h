#ifndef DUNGEON_LEVEL_TARGET_ACTION_DISPATCH_G00342_H
#define DUNGEON_LEVEL_TARGET_ACTION_DISPATCH_G00342_H
/* Target action dispatch shared declarations. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/dungeon_status.h"
#include "dungeon/level/floor_object_positions.h"
#include "dungeon/level.h"
#include "dungeon/level/trap_request_blocked.h"


struct ActorRecord;
/* One floor trap effect: the actor on the trap, the floor object's slot index and
 * the same index in the high half (call_slot_handler_and_update_status).
 * Handlers that read only the actor declare a prefix of this list. */
typedef s32 (*D_800DF2A8_fn)(struct ActorRecord *actor, s16 slot_index, s32 slot_bits);

/* extern */
/* extern */
/* extern */
#include "dungeon/actor/status.h"
extern s32 get_entity_effect_value(void *entry, s32 effect_id);
struct ActorRecord;
extern void clear_slots_of_type(struct ActorRecord *owner, s8 match_type);
extern s8 confusion_cleared_text[];
extern D_800DF2A8_fn floor_trap_effect_handlers[];

#include "dungeon/level/floor_object_sprite_sources.h"

/* Functions defined in this translation unit. */
s32 apply_speed_status_to_target(ActorRecord *target);
s32 clear_confusion_status(ActorRecord *object);

#endif
