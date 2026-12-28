#include "common.h"
#include "dungeon/item/message.h"
#include "dungeon/actor/state.h"
#include "dungeon/data.h"
#include "shared/actor_property_flags.h"
/* Build the status-effect name list for the actor's status flag word, comma-separated; returns the fallback when no flag is set. */
void *build_actor_talent_name_list(ActorRecord *actor, u8 *fallback)
{
    u8 *text;
    s16 count;
    u8 *result;
    u8 *saved_fallback;

    count = 0;
    saved_fallback = fallback;
    text = expand_text_control_codes(ability_list_heading_text, fallback);
    if (actor->creature.talent_flags & TALENT_QUICK) {
        text = expand_text_control_codes(quick_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count = 1;
    }
    if (actor->creature.talent_flags & TALENT_HP_INCREASED) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(hp_increased_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_MP_INCREASED) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(mp_increased_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_STRENGTH_INCREASED) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(strength_increased_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_HARD) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(hard_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_GROWTH_PROMOTED) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(growth_promoted_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_MAGIC_ATTACK_INCREASED) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(magic_attack_increased_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_MP_USE_DECREASED) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(mp_consumption_decreased_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_ELECTRIC_SHOCK) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(electric_shock_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_BRAINWASH_PROOF) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(brainwash_proof_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_RUSTPROOF) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(rustproof_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_SLEEP_PROOF) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(sleep_proof_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_CONFUSION_PROOF) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(confusion_proof_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_BLIND_PROOF) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(blinder_proof_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_PARALYSIS_PROOF) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(paralysis_proof_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_POISON_PROOF) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(poison_proof_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_SPELL_PROOF) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(spell_proof_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_ATROCIOUS) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(atrocious_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (actor->creature.talent_flags & TALENT_ATTACK_DOWN_RESIST) {
        if (count != 0) {
            text = expand_text_control_codes(status_name_separator, text);
        }
        text = expand_text_control_codes(attack_down_resist_ability_text, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text));
        count++;
    }
    if (count != 0) {
        result = expand_text_control_codes(fusion_period, text);
    } else {
        result = saved_fallback;
    }
    return result;
}
