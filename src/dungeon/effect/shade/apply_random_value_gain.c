#include "common.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect.h"

#include "dungeon/effect/screen.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "shared/actor_property_flags.h"

/* Applies a flag-adjusted value increase and updates the target. */
void apply_random_value_gain(ActorRecord *target, s32 amount_param, ActorRecord *source)
{
    s32 base_amount;
    s32 adjusted_amount;

    if (try_trigger_target_record_effect(target, ACTOR_ELEMENT_WIND, source) == 0) {
        base_amount = get_random_scaled_value(amount_param & 0xFF) + 0x10;
        adjusted_amount = base_amount;
        if (target->hp & 1) {
            adjusted_amount = base_amount + ((s16)base_amount >> 1);
        }
        target->hp_delta += adjusted_amount;
        cap_pending_actor_value_delta(target);
        base_amount = POPUP_FLASHING | 4;
        create_actor_value_popup(base_amount, target, target->hp_delta, 1);
        apply_clamped_actor_value_delta(target);
    }
}
