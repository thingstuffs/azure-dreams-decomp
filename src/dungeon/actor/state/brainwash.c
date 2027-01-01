#include "common.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"

/* Brainwashing: who is protected against it, and the change of sides.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Returns 1 if brainwashing is blocked: for a party member by either of the player's familiars, else by the actor's
 * own talent. */
s32 has_brainwash_protection(ActorRecord *entity) {
    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        s32 index;
        for (index = COLLAR_SLOT_BLUE; index >= COLLAR_SLOT_RED; index--) {
            ActorRecord *linked = dungeon_player_actor->actor.tail.player.familiars[index];
            if (linked != NULL && (linked->creature.talent_flags & TALENT_BRAINWASH_PROOF)) {
                return 1;
            }
        }
    } else if (entity->creature.talent_flags & TALENT_BRAINWASH_PROOF) {
        return 1;
    }
    return 0;
}

/* Tries to turn the target to the other side: a random value modulo the attacker's luck plus a quarter of its level
 * must reach 48. An opposite status is only cleared. Returns 1 when the target changed. */
u32 try_toggle_brainwash_status(ActorRecord *attacker, ActorRecord *target) {
    s32 roll;
    s16 toggle_result;
    s32 shifted;
    s32 chance;
    s32 base_chance;

    toggle_result = -1;
    if (has_brainwash_protection(target) != 0) {
        if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(target, brainwash_protected_message);
        }
        return 0;
    }
    roll = generate_random_value() & 0xFFFF;
    base_chance = attacker->creature.level >> 2;
    if (attacker->creature.luck != 0) {
        chance = roll % attacker->creature.luck + base_chance;
    } else {
        chance = base_chance;
    }
    if (chance >= 0x30) {
        if (attacker->creature.state_flags & ACTOR_PLAYER_SIDE) {
            if (!(target->creature.state_flags & ACTOR_PLAYER_SIDE)) {
                if (get_entity_effect_value(&target->creature, STATUS_BRAINWASH) != 0) {
                    end_actor_status_effects(target, STATUS_BRAINWASH);
                    toggle_result = 0;
                } else {
                    u8 *text_cursor;
                    void *message_start;

                    toggle_result = set_or_clear_actor_status_slot(target, STATUS_PLAYER_SIDE, 16);
                    if (toggle_result < 0) {
                        goto block_error;
                    }
                    text_cursor = get_unused_text_buffer();
                    message_start = text_cursor;
                    text_cursor = expand_text_control_codes(brainwash_player_side_prefix_text, text_cursor);
                    clear_byte_and_advance(
                        expand_text_control_codes(brainwash_period, append_entity_display_text(target, text_cursor)));
                    display_text_with_fullwidth_adjustment(message_start);
                }
            }
        } else if (target->creature.state_flags & ACTOR_PLAYER_SIDE) {
            if (get_entity_effect_value(&target->creature, STATUS_PLAYER_SIDE) != 0) {
                end_actor_status_effects(target, STATUS_PLAYER_SIDE);
                toggle_result = 0;
            } else {
                toggle_result = set_or_clear_actor_status_slot(target, STATUS_BRAINWASH, 16);
                if (toggle_result < 0) {
                    goto block_error;
                }
                display_message_after_actor_name(target, brainwash_applied_message);
            }
        }
    }
    shifted = toggle_result << 16;
    if (shifted < 0) {
block_error:
        if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(target, brainwash_blocked_message);
        }
        shifted = toggle_result << 16;
    }
    shifted = toggle_result << 16;
    return (u32) ~(shifted >> 16) >> 31;
}
