#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/item/message.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "dungeon/actor/state.h"


#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Apply an entity effect when a random roll passes its threshold. */
s32 try_apply_confusion_status(ActorRecord *ptr, s32 threshold_input, s32 kind_input) {
    s32 value;
    u16 threshold = threshold_input;
    s16 kind = kind_input;
    s32 roll;
    register s32 signed_threshold;
    s32 rng_result;

    rng_result = generate_random_value();
    value = ptr->luck;
    signed_threshold = rng_result & 0xFFFF;
    if (value != 0) {
        s32 divisor = (*(u32 *)ptr) >> 24;
        roll = signed_threshold % divisor;
    } else {
        roll = 0;
    }

    signed_threshold = ((s32)((u32)threshold << 16)) >> 16;
    if ((((s32)(roll < signed_threshold)) != 0) || (signed_threshold == 0xFF)) {
        if ((s16)set_or_clear_actor_status_slot(ptr, STATUS_CONFUSION, (s8)kind) >= 0) {
            adjust_source_value_and_finalize(ptr, confused_message);
            if (ptr->species == 0) {
                wrap_position_and_set_state_value(confusion_status_label[0]);
            }
            return 1;
        }
    }

    return 0;
}
