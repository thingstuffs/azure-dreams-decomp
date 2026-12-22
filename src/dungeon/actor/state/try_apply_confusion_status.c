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
s32 try_apply_confusion_status(ActorRecord *actor, s32 threshold_input, s32 kind_input) {
    s32 value;
    u16 threshold = threshold_input;
    s16 kind = kind_input;
    s32 roll;
    s32 signed_threshold;
    s32 rng_result;

    rng_result = generate_random_value();
    value = actor->luck;
    signed_threshold = rng_result & 0xFFFF;
    if (value != 0) {
        s32 divisor = (*(u32 *)actor) >> 24;
        roll = signed_threshold % divisor;
    } else {
        roll = 0;
    }

    signed_threshold = (s16)threshold;
    if ((((s32)(roll < signed_threshold)) != 0) || (signed_threshold == 0xFF)) {
        if ((s16)set_or_clear_actor_status_slot(actor, STATUS_CONFUSION, (s8)kind) >= 0) {
            adjust_source_value_and_finalize(actor, confused_message);
            if (actor->species == 0) {
                wrap_position_and_set_state_value(confusion_status_label[0]);
            }
            return 1;
        }
    }

    return 0;
}
