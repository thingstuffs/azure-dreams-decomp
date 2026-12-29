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
#include "shared/monster_ids.h"

/* Apply an entity effect when a random roll passes its threshold. */
s32 try_apply_confusion_status(ActorRecord *actor, s32 threshold_input, s32 duration) {
    s32 luck;
    s16 threshold = threshold_input;
    s16 short_duration = duration;
    s32 roll;
    s32 dividend_or_limit;
    s32 rng_result;

    rng_result = generate_random_value();
    luck = actor->creature.luck;
    dividend_or_limit = rng_result & 0xFFFF;
    if (luck != 0) {
        s32 divisor = (*(u32 *)actor) >> 24;
        roll = dividend_or_limit % divisor;
    } else {
        roll = 0;
    }

    dividend_or_limit = threshold;
    if (((roll < dividend_or_limit) != 0) || (dividend_or_limit == CONFUSION_ALWAYS)) {
        if (set_or_clear_actor_status_slot(actor, STATUS_CONFUSION, short_duration) >= 0) {
            display_message_after_actor_name(actor, confused_message);
            if (actor->creature.species == MONSTER_PLAYER) {
                show_hud_status_label(confusion_status_label[0]);
            }
            return 1;
        }
    }

    return 0;
}
