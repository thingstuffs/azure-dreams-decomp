#include "common.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect.h"

#include "dungeon/effect/screen.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "shared/actor_property_flags.h"

/* Heals the target by a random amount from the given value, half more when its HP is odd, unless a mirror or shield
 * catches the spell. */
void apply_large_random_wind_hp_gain(ActorRecord *target, s32 variant, ActorRecord *source) {
    s32 gain_or_flags;
    s32 adjusted_amount;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WIND, source) == 0) {
        gain_or_flags = get_random_scaled_value(variant & 0xFF) + 0x10;
        adjusted_amount = gain_or_flags;
        if (target->creature.hp & 1) {
            adjusted_amount = gain_or_flags + ((s16)gain_or_flags >> 1);
        }
        target->creature.hp_delta += adjusted_amount;
        cap_hp_delta_at_max_hp(target);
        gain_or_flags = POPUP_FLASHING | POPUP_PALETTE_HEAL_OR_EGG;
        create_actor_value_popup(gain_or_flags, target, target->creature.hp_delta, POPUP_SHRINK_OUT);
        apply_actor_hp_delta(target);
    }
}
