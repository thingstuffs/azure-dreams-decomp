/* Award experience, adjust levels and stats, and track pending actions and departing actors. */
#include "dungeon/player/familiar_record.h"
#include "dungeon/player/object.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/player/object/experience.h"
#include "dungeon/data.h"
#include "engine/entity/effect_slots.h"
#include "shared/game_state.h"
#include "dungeon/item/message.h"
#include "dungeon/globals.h"
#include "shared/actor_property_flags.h"
#include "sdk/libgte.h"
#include "dungeon/player.h"
#include "shared/monster_ids.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/action_handlers_data.h"
#include "engine/entity/experience_data.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "engine/town.h"
#include "engine/item.h"
#include "dungeon/effect.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "engine/entity.h"
#include "dungeon/player/object/can_entity_gain_level.h"
#include "shared/def_table.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "shared/dungeon_floor.h"
#include "dungeon/monster/tyrant/actions.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "shared/spell_ids.h"

#define PENDING_EXP_MASK 0xFFFF

/* Checks whether an entity can level up with its current experience. */
s16 can_entity_gain_level(struct ActorRecord *entity) {
    s16 can_level_up = 0;
    s32 *exp_table;
    s32 *exp_entry;
    u8 level;

    if ((s8)entity->creature.species < 0) {
        return 0;
    }
    /*
     * BUG: Salamanders can qualify for level-up after their last attack disables the callback that clears
     * their EXP. An off-screen kill can then make the pending EXP owner block its own removal.
     * Found and documented by the Azure Dreams community
     * (adrando.com/guide/bugs.html).
     */
    if (entity->creature.level >= ACTOR_LEVEL_MAX) {
        return 0;
    }
    if (get_entity_effect_value(&entity->creature, STATUS_FROG) != 0) {
        return 0;
    }
    if (entity->creature.state_flags & ACTOR_LIFTED) {
        return can_level_up;
    }
    if (entity->creature.species == MONSTER_PLAYER) {
        if (dungeon_player_actor->actor.action_id == PLAYER_STATE_HATCH_EGG) {
            return can_level_up;
        }
    }
    if (entity->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
        return can_level_up;
    }
         /* The threshold is read through separate locals because the direct index does not match. */
    level = entity->creature.level;
    exp_table = entity_level_thresholds;
    exp_entry = &exp_table[level];
         /* The threshold is read through separate locals because the direct index does not match. */
    if ((u32)*exp_entry <= (u32)entity->creature.experience) {
        can_level_up++;
    }
    return can_level_up;
}

/* SpellDefinition.element_flags stores the level adjustment elements above the low nibble. */
#define SPELL_LEVEL_ELEMENT_SHIFT 4 /* Align the spell element bits with the actor properties for a level change */

/* Upper bound for FamiliarRecord.exp_reward. */
#define EXP_REWARD_MAX 0xFFFF /* Cap the experience for defeating this actor before any party bonuses */

/* Indices into SpeciesGrowthEntry.growth used when an actor gains or loses a level. */
enum GrowthIndex {
    GROWTH_ATTACK = 0, /* Scale the change in attack with level */
    GROWTH_DEFENSE = 1, /* Scale the change in defense with level */
    GROWTH_AGILITY = 2, /* Scale the change in agility with level */
    GROWTH_LUCK = 3, /* Scale the change in luck with level */
    GROWTH_MP = 4, /* Scale the change in maximum MP with level */
    GROWTH_HP = 5, /* Scale the change in maximum HP with level */
    GROWTH_EXP_REWARD = 6, /* Adjust the experience for defeating this actor as its level changes */
};

/* Raise the entity one level, update its stats, XP reward and spell levels, and optionally show a message. */
s32 raise_entity_level(ActorRecord *actor, s32 notify_level_gain) {
    u8 spell_raised[ACTOR_ABILITY_COUNT];
    u8 *stat_growth;
    const MonsterInitialStats *initial_stats;
    s32 old_level;
    s32 old_growth_step;
    s32 species_id;
    s32 growth_product_or_slot;
    void *message;
    void *text_end;
    s32 old_stat;
    s32 level_product;
    s32 level_squared;

    if (actor->creature.level < ACTOR_LEVEL_MAX) {
        s32 old_base;
        s32 curve_value;
        s32 old_linear;
        s32 old_curve;
        s32 new_linear;
        s32 new_curve;
        s32 new_sum;
        s32 new_base;
        s32 new_stat;
        s32 old_sum;
        s32 max_hp;
        s32 old_max_hp;
        s32 base_mp;
        s32 mp_scaled;
        s32 new_mp_product;
        s32 new_mp;
        s32 max_mp;
        s32 old_max_mp;
        s32 attack_scaled;
        s32 new_attack;
        s32 old_attack;
        s32 prev_step;
        s32 species_stat;
        s32 growth_term;
        s32 adjusted_stat;
        s32 old_defense;
        s16 base_xp;
        u32 linear_xp;
        s32 xp_growth;
        s32 xp_sum;
        s32 growth_product;
        u32 xp_given;
        s32 gain_term_or_popup_flags;
        old_level = actor->creature.level;
        species_id = actor->creature.species;
        actor->creature.level = old_level + 1;
        stat_growth = species_growth_table[species_id].growth;
        old_growth_step = old_level - 1;
        initial_stats = &species_base_stats[species_id];

        curve_value = SquareRoot12((old_growth_step * stat_growth[GROWTH_HP]) << 11);
        old_base = initial_stats->hp;
        old_linear = stat_growth[GROWTH_HP] * old_growth_step;
        if (old_linear < 0) {
            old_linear += 0xF;
        }
        old_curve = stat_growth[GROWTH_HP] * curve_value;
        old_sum = old_base + (old_linear >> 4);
        old_stat = old_sum + (old_curve / 32768);

        level_product = old_level * stat_growth[GROWTH_HP];
        curve_value = SquareRoot12(level_product << 11);
        new_base = initial_stats->hp;
        new_linear = stat_growth[GROWTH_HP] * old_level;
        if (new_linear < 0) {
            new_linear += 0xF;
        }
        new_curve = stat_growth[GROWTH_HP] * curve_value;
        new_sum = new_base + (new_linear >> 4);
        if (new_curve < 0) {
            new_curve += 0x7FFF;
            new_stat = new_sum + (new_curve >> 15);
        } else {
            new_stat = new_sum + (new_curve >> 15);
        }

        max_hp = actor->creature.level_max_hp;
        old_max_hp = max_hp;
        max_hp += new_stat - old_stat;
        if ((u32)max_hp >= ACTOR_STAT_LIMIT) {
            max_hp = ACTOR_STAT_MAX;
        }
        gain_term_or_popup_flags = max_hp - old_max_hp;
        actor->creature.level_max_hp = max_hp;
        /*
         * BUG: HP growth is added directly to a byte even when doubled HP is already 255. It wraps instead
         * of saturating; a full-health Naplass can reach zero HP on leveling up.
         */
        actor->creature.hp += gain_term_or_popup_flags;

        mp_scaled = stat_growth[GROWTH_MP];
        base_mp = initial_stats->mp;
        growth_product_or_slot = mp_scaled * base_mp;
        mp_scaled = growth_product_or_slot * old_growth_step;
        if (mp_scaled < 0) {
            mp_scaled += 0x3FF;
        }
        new_mp_product = growth_product_or_slot * old_level;
        old_stat = initial_stats->mp + (mp_scaled >> 10);
        new_mp = initial_stats->mp + (new_mp_product / 1024);
        max_mp = actor->creature.level_max_mp;
        old_max_mp = max_mp;
        max_mp += new_mp - old_stat;
        if ((u32)max_mp >= ACTOR_STAT_LIMIT) {
            max_mp = ACTOR_STAT_MAX;
        }
        gain_term_or_popup_flags = max_mp - old_max_mp;
        actor->creature.level_max_mp = max_mp;
        actor->creature.mp += gain_term_or_popup_flags;

        attack_scaled = stat_growth[GROWTH_ATTACK];
        growth_product_or_slot = attack_scaled * initial_stats->attack;
        attack_scaled = growth_product_or_slot * old_growth_step;
        new_attack = actor->creature.attack;
        old_attack = new_attack;
        if (attack_scaled < 0) {
            attack_scaled += 0x3F;
        }
        gain_term_or_popup_flags = growth_product_or_slot * old_level;
        old_stat = initial_stats->attack + (attack_scaled >> 6);
        if (gain_term_or_popup_flags < 0) {
            gain_term_or_popup_flags += 0x3F;
        }
        new_attack += (initial_stats->attack + (gain_term_or_popup_flags >> 6)) - old_stat;
        if ((u32)new_attack >= ACTOR_STAT_LIMIT) {
            new_attack = ACTOR_STAT_MAX;
        }
        gain_term_or_popup_flags = new_attack - old_attack;
        actor->creature.attack = new_attack;
        /*
         * BUG: doubled attack can already be 255 while base attack still grows. This byte addition wraps;
         * a full-strength Arachne can reach zero attack on leveling up.
         */
        actor->creature.current_attack += gain_term_or_popup_flags;

        prev_step = old_level - 1;

        growth_term = stat_growth[GROWTH_DEFENSE];
        species_stat = initial_stats->defense;
        growth_product_or_slot = growth_term * species_stat;
        growth_term = growth_product_or_slot * prev_step;
        adjusted_stat = actor->creature.defense;
        old_defense = adjusted_stat;
        if (growth_term < 0) {
            growth_term += 0x3F;
        }
        gain_term_or_popup_flags = growth_product_or_slot * old_level;
        old_stat = species_stat + (growth_term >> 6);
        if (gain_term_or_popup_flags < 0) {
            gain_term_or_popup_flags += 0x3F;
        }
        growth_term = gain_term_or_popup_flags >> 6;
        new_stat = species_stat + growth_term;
        adjusted_stat += new_stat - old_stat;
        if ((u32)adjusted_stat >= ACTOR_STAT_LIMIT) {
            adjusted_stat = ACTOR_STAT_MAX;
        }
        gain_term_or_popup_flags = adjusted_stat - old_defense;
        actor->creature.defense = adjusted_stat;
        /*
         * BUG: doubled defense can already be 255 while base defense still grows. This byte addition
         * wraps; a full-strength Metal can drop to 1 defense on leveling up.
         */
        actor->creature.current_defense += gain_term_or_popup_flags;

        growth_term = stat_growth[GROWTH_AGILITY];
        species_stat = initial_stats->agility;
        growth_product_or_slot = growth_term * species_stat;
        growth_term = growth_product_or_slot * prev_step;
        adjusted_stat = actor->creature.agility;
        if (growth_term < 0) {
            growth_term += 0x3F;
        }
        gain_term_or_popup_flags = growth_product_or_slot * old_level;
        old_stat = species_stat + (growth_term >> 6);
        if (gain_term_or_popup_flags < 0) {
            gain_term_or_popup_flags += 0x3F;
        }
        growth_term = gain_term_or_popup_flags >> 6;
        new_stat = species_stat + growth_term;
        adjusted_stat += new_stat - old_stat;
        if ((u32)adjusted_stat >= ACTOR_STAT_LIMIT) {
            adjusted_stat = ACTOR_STAT_MAX;
        }
        actor->creature.agility = adjusted_stat;

        growth_term = stat_growth[GROWTH_LUCK];
        species_stat = initial_stats->luck;
        growth_product_or_slot = growth_term * species_stat;
        growth_term = growth_product_or_slot * prev_step;
        adjusted_stat = actor->creature.luck;
        if (growth_term < 0) {
            growth_term += 0x3FF;
        }
        gain_term_or_popup_flags = growth_product_or_slot * old_level;
        old_stat = species_stat + (growth_term >> 10);
        if (gain_term_or_popup_flags < 0) {
            gain_term_or_popup_flags += 0x3FF;
        }
        growth_term = gain_term_or_popup_flags >> 10;
        new_stat = species_stat + growth_term;
        adjusted_stat += new_stat - old_stat;
        if ((u32)adjusted_stat >= ACTOR_STAT_LIMIT) {
            adjusted_stat = ACTOR_STAT_MAX;
        }
        actor->creature.luck = adjusted_stat;

        base_xp = initial_stats->exp_reward;
        linear_xp = old_level * base_xp;
        xp_growth = stat_growth[GROWTH_EXP_REWARD] * old_level;
        level_squared = old_level * old_level;
        xp_sum = base_xp + xp_growth;
        growth_product = level_squared * xp_sum;
        xp_given = base_xp + linear_xp;
        xp_given += (growth_product / 512);
        if (xp_given > EXP_REWARD_MAX) {
            xp_given = EXP_REWARD_MAX;
        }
        actor->creature.exp_reward = xp_given;

        if (actor->creature.species != MONSTER_PLAYER) {
            u8 *gained_base;
            s32 gained_flag;
            SpellDefinition *ability_table;
            s32 bonus_divisor;
            u8 *ability_base;
            u8 *gained;
            s32 spell_id_or_level;

            growth_product_or_slot = ACTOR_LAST_ABILITY_SLOT;
            gained_base = spell_raised;
            ability_table = spell_definitions;
            gained_flag = 1;
            bonus_divisor = ACTOR_LEVEL_LIMIT - old_level;
            /* BYTES: A loop over the ability array changes the order of the values set before it. */
            ability_base = ((u8 *)actor) + 6;
loop_0:
            gained = gained_base + growth_product_or_slot;
            *gained = 0;
            spell_id_or_level = ability_base[8];
            if (spell_id_or_level != SPELL_NONE) {
                s32 type_mask = ability_table[spell_id_or_level].element_flags >> SPELL_LEVEL_ELEMENT_SHIFT;
                if ((type_mask & actor->creature.property_flags) || !(type_mask & ACTOR_ELEMENT_MASK)) {
                    s32 ability_level = ability_base[10];
                    if ((u32)ability_level < 99U) {
                        s32 new_level;
                        s32 level_bonus;
                        ability_base[10] = ability_level + 1;
                        *gained = gained_flag;
                        spell_id_or_level = ability_base[10];
                        level_bonus = 99;
                        level_bonus -= spell_id_or_level;
                        level_bonus /= bonus_divisor;
                        new_level = level_bonus + spell_id_or_level;
                        if (new_level >= 100) {
                            new_level = 99;
                        }
                        ability_base[10] = new_level;
                    }
                }
            }
            growth_product_or_slot -= 1;
            ability_base -= 3;
            if (growth_product_or_slot >= 0)
                goto loop_0;
        }

        apply_entity_effects(&actor->creature);

        if ((s16)notify_level_gain != LEVEL_UP_NO_MESSAGE) {
            if (!(system_update_flags & LOG_PLAYBACK)) {
                dungeon_event_pending_flag = 1;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
            }
            gain_term_or_popup_flags = POPUP_FLASHING | POPUP_PALETTE_DAMAGE;
            if ((actor->creature.property_flags & ACTOR_BASE_PLAYER_SIDE) != 0) {
                gain_term_or_popup_flags = POPUP_FLASHING | POPUP_PALETTE_PLAYER_SIDE;
            }
            create_actor_value_popup(gain_term_or_popup_flags, actor, POPUP_LABEL_LEVEL_UP, POPUP_SHRINK_OUT);

            message = get_unused_text_buffer();
            text_end = expand_text_control_codes(dungeon_level_up_banner_message, message);
            text_end = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_end);
            text_end = append_entity_display_text(actor, text_end);
            text_end = expand_text_control_codes(dungeon_level_now_level_infix_message, text_end);
            text_end = format_fullwidth_decimal(actor->creature.level, text_end);
            text_end = expand_text_control_codes(fullwidth_period, text_end);

            if (actor->creature.species != MONSTER_PLAYER &&
                ((actor->creature.property_flags & ACTOR_PARTY_MEMBER) != 0)) {
                for (growth_product_or_slot = 0; growth_product_or_slot < ACTOR_ABILITY_COUNT;
                     growth_product_or_slot++) {
                    if (spell_raised[growth_product_or_slot] != 0) {
                        text_end = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_end);
                        text_end = expand_text_control_codes(
                            spell_definitions[actor->creature.abilities[growth_product_or_slot].id].normal_name,
                            text_end);
                        text_end = expand_text_control_codes(dungeon_level_stat_level_infix_message, text_end);
                        text_end = expand_text_control_codes(dungeon_level_increased_tail_message, text_end);
                    }
                }
            }

            if (!(system_update_flags & LOG_PLAYBACK)) {
                text_end = write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, text_end);
                text_end = write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE, text_end);
                text_end = append_native_call_address(clear_counted_action_address, text_end);
            }
            clear_byte_and_advance(text_end);
            display_text_with_fullwidth_adjustment(message);
        }
    }
}

/* Lower an entity by one level, adjust its stats and spells, and optionally show a message. */
s32 lower_entity_level(ActorRecord *body, s32 notify_level_loss) {
    s32 base_hp;
    s32 hp_curve;
    s32 lower_hp_growth;
    s32 lower_hp_curve;
    s32 upper_hp_base;
    s32 upper_hp_growth;
    s32 upper_hp_curve;
    s32 upper_hp;
    s32 lower_hp_base;
    s32 new_max_hp;
    s32 lower_growth;
    s32 upper_mp;
    s32 max_mp_calc;
    s32 upper_attack;
    s32 new_attack;
    s32 stat_level_offset;
    s32 species_stat;
    s32 upper_level_stat;
    s32 adjusted_stat;
    u8 spell_lowered[ACTOR_ABILITY_COUNT];
    u8 *stat_growth;
    const MonsterInitialStats *initial_stats;
    s32 level;
    s32 level_offset;
    s32 monster_id;
    s32 growth_product_or_slot;
    void *message_start;
    void *message_end;
    s32 lower_stat;
    s32 growth_or_spell_id;
    s32 level_squared;
    s32 *xp_table;
    s16 base_xp;
    s32 linear_xp;
    u32 xp_growth;
    s32 xp_factor;
    s32 growth_product;
    u32 xp_given;

    if (body->creature.level < 2U) {
        return 0;
    }
    /*
     * BUG: level loss subtracts the evolved species' growth from inherited stats but only repairs exactly
     * zero. Negative results wrap around in the byte (-1 reads as 255); clamp them before byte stores.
     * Found and documented by the Azure Dreams community
     * (adrando.com/guide/bugs.html).
     */
    body->creature.level -= 1;
    level = body->creature.level;
    monster_id = body->creature.species;
    xp_table = entity_level_thresholds;
    body->creature.experience = xp_table[level] - 1;
    stat_growth = species_growth_table[monster_id].growth;
    level_offset = level - 1;
    initial_stats = &species_base_stats[monster_id];

    hp_curve = SquareRoot12((level_offset * stat_growth[GROWTH_HP]) << 11);
    base_hp = initial_stats->hp;
    growth_or_spell_id = stat_growth[GROWTH_HP];
    lower_hp_growth = growth_or_spell_id * level_offset;
    if (lower_hp_growth < 0) {
        lower_hp_growth += 0xF;
    }
    lower_hp_curve = growth_or_spell_id * hp_curve;
    lower_hp_base = base_hp + (lower_hp_growth >> 4);
    if (lower_hp_curve < 0) {
        lower_hp_curve += 0x7FFF;
    }
    lower_stat = lower_hp_base + (lower_hp_curve >> 15);

    hp_curve = SquareRoot12((level * growth_or_spell_id) << 11);
    upper_hp_base = initial_stats->hp;
    upper_hp_growth = stat_growth[GROWTH_HP] * level;
    if (upper_hp_growth < 0) {
        upper_hp_growth += 0xF;
    }
    upper_hp_curve = stat_growth[GROWTH_HP] * hp_curve;
    upper_hp_growth = upper_hp_base + (upper_hp_growth >> 4);
    upper_hp = upper_hp_growth + (upper_hp_curve / 32768);

    new_max_hp = body->creature.level_max_hp + (lower_stat - upper_hp);
    if (new_max_hp == 0) {
        new_max_hp = 1;
    }
    body->creature.level_max_hp = new_max_hp;

    lower_growth = stat_growth[GROWTH_MP];
    lower_stat = lower_growth * initial_stats->mp;
    lower_growth = lower_stat * level_offset;
    if (lower_growth < 0) {
        lower_growth += 0x3FF;
    }
    max_mp_calc = lower_stat * level;
    lower_stat = initial_stats->mp + (lower_growth >> 10);
    if (max_mp_calc < 0) {
        max_mp_calc += 0x3FF;
    }
    upper_mp = initial_stats->mp + (max_mp_calc >> 10);
    max_mp_calc = body->creature.level_max_mp + (lower_stat - upper_mp);
    if (max_mp_calc == 0) {
        max_mp_calc = 1;
    }
    body->creature.level_max_mp = max_mp_calc;

    lower_growth = stat_growth[GROWTH_ATTACK];
    growth_product_or_slot = lower_growth * initial_stats->attack;
    lower_growth = growth_product_or_slot * level_offset;
    new_attack = body->creature.attack;
    if (lower_growth < 0) {
        lower_growth += 0x3F;
    }
    growth_or_spell_id = growth_product_or_slot * level;
    lower_stat = initial_stats->attack + (lower_growth >> 6);
    if (growth_or_spell_id < 0) {
        growth_or_spell_id += 0x3F;
    }
    upper_attack = initial_stats->attack + (growth_or_spell_id >> 6);
    new_attack += lower_stat - upper_attack;
    if (new_attack == 0) {
        new_attack = 1;
    }
    body->creature.attack = new_attack;

    stat_level_offset = level - 1;
    lower_growth = stat_growth[GROWTH_DEFENSE];
    species_stat = initial_stats->defense;
    growth_product_or_slot = lower_growth * species_stat;
    lower_growth = growth_product_or_slot * stat_level_offset;
    adjusted_stat = body->creature.defense;
    if (lower_growth < 0) {
        lower_growth += 0x3F;
    }
    growth_or_spell_id = growth_product_or_slot * level;
    lower_stat = species_stat + (lower_growth >> 6);
    if (growth_or_spell_id < 0) {
        growth_or_spell_id += 0x3F;
    }
    upper_level_stat = species_stat + (growth_or_spell_id >> 6);
    adjusted_stat += lower_stat - upper_level_stat;
    if (adjusted_stat == 0) {
        adjusted_stat = 1;
    }
    body->creature.defense = adjusted_stat;

    lower_growth = stat_growth[GROWTH_AGILITY];
    species_stat = initial_stats->agility;
    growth_product_or_slot = lower_growth * species_stat;
    lower_growth = growth_product_or_slot * stat_level_offset;
    adjusted_stat = body->creature.agility;
    if (lower_growth < 0) {
        lower_growth += 0x3F;
    }
    growth_or_spell_id = growth_product_or_slot * level;
    lower_stat = species_stat + (lower_growth >> 6);
    if (growth_or_spell_id < 0) {
        growth_or_spell_id += 0x3F;
    }
    upper_level_stat = species_stat + (growth_or_spell_id >> 6);
    adjusted_stat += lower_stat - upper_level_stat;
    if (adjusted_stat == 0) {
        adjusted_stat = 1;
    }
    body->creature.agility = adjusted_stat;

    lower_growth = stat_growth[GROWTH_LUCK];
    species_stat = initial_stats->luck;
    growth_product_or_slot = lower_growth * species_stat;
    lower_growth = growth_product_or_slot * stat_level_offset;
    adjusted_stat = body->creature.luck;
    if (lower_growth < 0) {
        lower_growth += 0x3FF;
    }
    growth_or_spell_id = growth_product_or_slot * level;
    lower_stat = species_stat + (lower_growth >> 10);
    if (growth_or_spell_id < 0) {
        growth_or_spell_id += 0x3FF;
    }
    upper_level_stat = species_stat + (growth_or_spell_id >> 10);
    adjusted_stat += lower_stat - upper_level_stat;
    if (adjusted_stat == 0) {
        adjusted_stat = 1;
    }
    body->creature.luck = adjusted_stat;

    base_xp = initial_stats->exp_reward;
    linear_xp = level * base_xp;
    xp_growth = stat_growth[GROWTH_EXP_REWARD] * level;
    level_squared = level * level;
    xp_factor = base_xp + xp_growth;
    growth_product = level_squared * xp_factor;
    xp_given = base_xp + linear_xp;
    xp_given += (growth_product / 512);
    if (xp_given > EXP_REWARD_MAX) {
        xp_given = EXP_REWARD_MAX;
    }
    body->creature.exp_reward = xp_given;

    if (body->creature.species != MONSTER_PLAYER) {
        u8 *lowered_by_slot;
        SpellDefinition *spell_table;
        u8 *lowered_flag;
        s32 lowered_marker;

        growth_product_or_slot = ACTOR_LAST_ABILITY_SLOT;
        lowered_by_slot = spell_lowered;
        spell_table = spell_definitions;
        lowered_marker = 1;
        while (growth_product_or_slot >= 0) {
            lowered_flag = lowered_by_slot + growth_product_or_slot;
            *lowered_flag = 0;
            growth_or_spell_id = body->creature.abilities[growth_product_or_slot].id;
            if (growth_or_spell_id != SPELL_NONE &&
                (((spell_table[growth_or_spell_id].element_flags >> SPELL_LEVEL_ELEMENT_SHIFT) &
                  body->creature.property_flags) != 0)) {
                u8 spell_level = body->creature.abilities[growth_product_or_slot].stored_level;
                if (spell_level >= 2U) {
                    body->creature.abilities[growth_product_or_slot].stored_level = spell_level - 1;
                    *lowered_flag = lowered_marker;
                }
            }
            growth_product_or_slot -= 1;
        }
    }

    apply_entity_effects(&body->creature);

    if (body->creature.max_hp < body->creature.hp) {
        body->creature.hp = body->creature.max_hp;
    }
    if (body->creature.max_mp < body->creature.mp) {
        body->creature.mp = body->creature.max_mp;
        body->creature.mp_fraction = MP_FRACTION_MAX;
    }
    if (body->creature.base_attack < body->creature.current_attack) {
        body->creature.current_attack = body->creature.base_attack;
    }
    if (body->creature.base_defense < body->creature.current_defense) {
        body->creature.current_defense = body->creature.base_defense;
    }

    if ((s16)notify_level_loss == 0) {
        return 1;
    }
    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
        dungeon_event_pending_flag = 1;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    create_actor_value_popup(POPUP_FLASHING | POPUP_PALETTE_DAMAGE, body, POPUP_LABEL_LEVEL_DOWN, POPUP_SHRINK_OUT);
    play_sound_if_enabled(AUDIO_HARM);

    message_start = get_unused_text_buffer();
    message_end = expand_text_control_codes(dungeon_level_down_banner_message, message_start);
    message_end = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, message_end);
    message_end = append_entity_display_text(body, message_end);
    message_end = expand_text_control_codes(dungeon_level_demoted_to_level_infix_message, message_end);
    message_end = format_fullwidth_decimal(body->creature.level, message_end);
    message_end = expand_text_control_codes(fullwidth_period, message_end);

    if (body->creature.species != MONSTER_PLAYER && ((body->creature.property_flags & ACTOR_PARTY_MEMBER) != 0)) {
        growth_product_or_slot = 0;
        do {
            if (spell_lowered[growth_product_or_slot] != 0) {
                message_end = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, message_end);
                message_end = expand_text_control_codes(
                    spell_definitions[body->creature.abilities[growth_product_or_slot].id].normal_name, message_end);
                message_end = expand_text_control_codes(dungeon_level_stat_decrease_level_infix_message, message_end);
                message_end = expand_text_control_codes(dungeon_level_decreased_tail_message, message_end);
            }
        } while (++growth_product_or_slot < ACTOR_ABILITY_COUNT);
    }

    if (!(system_update_flags & LOG_PLAYBACK)) {
        message_end = write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, message_end);
        message_end = write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE, message_end);
        message_end = append_native_call_address(clear_counted_action_address, message_end);
    }
    clear_byte_and_advance(message_end);
    display_text_with_fullwidth_adjustment(message_start);
    return 1;
}

/* Clears dungeon_event_pending_flag and decrements the pending action count. */
void clear_counted_action(void) {

    dungeon_event_pending_flag = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
}

/* Store tile coordinates as centered positions in 64-unit tiles. */
void set_record_integer_tile_center(ObjectPosition *position, s32 tile_x, s32 tile_y) {
    position->x.w.i = ((tile_x << 16) >> 10) + TILE_SIZE / 2;
    position->y.w.i = ((tile_y << 16) >> 10) + TILE_SIZE / 2;
}

/* Returns 1 while the camera transition timer runs, except while the action log is being restored. */
s16 is_dungeon_action_blocked(void) {
    if (!(GAME_STATE->log.head.flags & LOG_RESTORE) && camera_transition_timer) {
        return 1;
    }
    return 0;
}

/* Takes the action slot for the actor if it is free and nothing else is pending. Returns 0 if the actor holds it and
 * may act now, else 1. */
s16 try_claim_dungeon_action_slot(ActorRecord *actor) {
    ActorRecord *current_actor = g_dungeon_status.active_actor;

    if (current_actor != actor) {
        if (current_actor != NULL) {
            return 1;
        }
        if (g_dungeon_status.pending_display_owner != NULL) {
            return 1;
        }
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return 1;
        }
        if (g_dungeon_status.flags & TURN_PLAYER_STEP) {
            return 1;
        }
        g_dungeon_status.active_actor = actor;
    }
    return is_dungeon_action_blocked();
}

/* Return whether any checked global state value or flag is set. */
s16 has_pending_dungeon_activity(ActorRecord *unused_actor) {
    if (g_dungeon_status.active_actor != NULL ||
        g_dungeon_status.pending_display_owner != NULL ||
        g_dungeon_status.activity_counts.word != 0 ||
        (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) != 0) {
        return 1;
    }
    return 0;
}

/* Returns 1 while g_dungeon_status has an active actor, a pending display owner or pending actions, else 0. */
s16 has_pending_actor_or_turn_action(ActorRecord *unused_actor) {

    if (g_dungeon_status.active_actor != NULL || g_dungeon_status.pending_display_owner != NULL ||
        (s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
        return 1;
    }
    return 0;
}

/* Returns 1 while g_dungeon_status has an active actor or pending actions, else 0. */
s16 has_active_actor_or_pending_action(ActorRecord *body) {
    s32 has_value;

    has_value = 0;
    if ((g_dungeon_status.active_actor != NULL) ||
        ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0)) {
        has_value = 1;
    }
    return has_value;
}

/* Returns 1 if the actor has less than 64 MP, else 0. */
s16 has_low_actor_mp(ActorRecord *actor) {
    return actor->creature.mp < 0x40U;
}

/* Checks entity status and shared flags against another entity. */
s16 check_entity_interaction_compatibility(ActorRecord *entity, ActorRecord *other_entity) {
    s32 side_differs;

    if (other_entity == NULL) {
        return 0;
    }
    if (entity->creature.state_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        return 1;
    }
    if (entity->creature.species == MONSTER_TYRANT &&
        (entity->action_state_flags & TYRANT_WILD)) {
        return 1;
    }
    if ((other_entity->creature.property_flags & ACTOR_PARTY_MEMBER) &&
        (entity->creature.property_flags & ACTOR_PARTY_MEMBER)) {
        return get_entity_effect_value(&entity->creature, STATUS_BRAINWASH) != 0;
    }
    side_differs = (entity->creature.state_flags ^ other_entity->creature.state_flags) & ACTOR_PLAYER_SIDE;
    return side_differs;
}

/* The pending experience total spans pending_experience_high and pending_experience_low. */
#define PENDING_EXP_MAX 0xFFFF /* Cap the accumulated award before splitting it into two saved bytes */

/* Adds experience to the actor's pending total, capped at 0xFFFF, and sets FLOOR_LEVEL_UP_PENDING. */
void accumulate_experience_award(ActorRecord *actor, u16 amount) {
    u32 pending_experience;

    pending_experience = (actor->creature.pending_experience_high << 8) | actor->creature.pending_experience_low;
    pending_experience += amount;
    if (pending_experience > PENDING_EXP_MAX) {
        pending_experience = PENDING_EXP_MAX;
    }
    actor->creature.pending_experience_high = pending_experience >> 8;
    actor->creature.pending_experience_low = pending_experience;
    dungeon_floor_flags |= FLOOR_LEVEL_UP_PENDING;
}

/* Award experience to the target or its party and display experience popups. */
s32 distribute_experience_awards(ActorRecord *defeated_actor) {
    ActorRecord *global_member;
    ActorRecord *member;
    s32 recipient_count;
    s32 member_index;
    s32 level_delta;
    s32 award;
    s32 experience;
    s32 bonus_shift;

    experience = 0;
    if (defeated_actor->creature.target == NULL) {
        return experience;
    }
    if ((s8)defeated_actor->creature.target->creature.species >= 0) {
        experience = defeated_actor->creature.exp_reward;
        if (defeated_actor->creature.target->creature.talent_flags & TALENT_GROWTH_PROMOTED) {
            experience *= 2;
        }

        if (defeated_actor->creature.talent_flags & TALENT_REWARD_DOUBLED) {
            experience *= 2;
        }
        recipient_count = 1;

        for (member_index = COLLAR_SLOT_BLUE; member_index >= COLLAR_SLOT_RED; member_index--) {
            member = dungeon_player_actor->actor.tail.player.familiars[member_index];
            if (member != NULL && member->creature.hp != 0) {
                recipient_count++;
            }
        }

        experience = (experience + recipient_count - 1) / recipient_count;

        if (defeated_actor->creature.target->creature.property_flags & ACTOR_PARTY_MEMBER) {
            for (member_index = COLLAR_SLOT_BLUE; member_index >= COLLAR_SLOT_RED; member_index--) {
                member = dungeon_player_actor->actor.tail.player.familiars[member_index];
                if ((member != NULL) && (member->creature.hp != 0)) {
                    level_delta = member->creature.level - defeated_actor->creature.level;
                    award = experience;
                    if (level_delta < 0) {
                        /*
                         * BUG: Possible original bug: level_delta is already negative, so '< 2' always gives shift zero and
                         * doubles XP. The apparent half-bonus tier for a small level gap is unreachable.
                         */
                        bonus_shift = level_delta < 2 ? 0 : 1;
                        award = experience + (experience >> bonus_shift);
                    }
                    create_actor_value_popup(POPUP_EXPERIENCE | POPUP_PALETTE_PLAYER_SIDE, member, award,
                                             POPUP_SHRINK_OUT);
                    /*
                     * BUG: masking the award to 16 bits wraps EXP above 65535 before the accumulator can
                     * saturate it. Clamp the wide award first.
                     * Found and documented by the Azure Dreams community
                     * (adrando.com/guide/bugs.html).
                     */
                    accumulate_experience_award(member, award & PENDING_EXP_MASK);
                }
            }

            global_member = &dungeon_player_actor->actor;
            if (global_member->creature.hp == 0) {
                return 0;
            }
            level_delta = global_member->creature.level - defeated_actor->creature.level;
            award = experience;
            if (level_delta < 0) {
                /*
                 * BUG: Possible original bug: level_delta is already negative, so '< 2' always gives shift zero and doubles
                 * XP. The apparent half-bonus tier for a small level gap is unreachable.
                 */
                bonus_shift = level_delta < 2 ? 0 : 1;
                award = experience + (experience >> bonus_shift);
            }
            /*
             * BUG: masking the award to 16 bits wraps EXP above 65535 before the accumulator can saturate it.
             * Clamp the wide award first.
             * Found and documented by the Azure Dreams community
             * (adrando.com/guide/bugs.html).
             */
            accumulate_experience_award(global_member, award & PENDING_EXP_MASK);
            create_actor_value_popup(POPUP_EXPERIENCE | POPUP_PALETTE_PLAYER_SIDE, &dungeon_player_actor->actor, award,
                                     POPUP_SHRINK_OUT);
            return award;
        }

        experience = defeated_actor->creature.exp_reward;
        accumulate_experience_award(defeated_actor->creature.target, experience);
        create_actor_value_popup((defeated_actor->creature.target->creature.property_flags & ACTOR_BASE_PLAYER_SIDE)
                                     ? POPUP_EXPERIENCE | POPUP_PALETTE_PLAYER_SIDE
                                     : POPUP_EXPERIENCE | POPUP_PALETTE_DAMAGE,
                                 defeated_actor->creature.target, defeated_actor->creature.exp_reward,
                                 POPUP_SHRINK_OUT);
    }
    return experience;
}

/* Awards experience when source and target flags permit it and displays the defeat and experience
   messages. */
void distribute_experience_and_report_gains(ActorRecord *entity) {
    u8 *target_message;
    u8 *message_start;
    u8 *party_message;
    s32 party_bit;
    s32 defeated_property_flags;
    s32 xp_award;
    s32 both_in_party;
    ItemRecord *species_entry;
    ActorRecord *targetEntity;
    ActorRecord *targetState;
    ActorRecord *targetData;

    xp_award = 0;
    targetEntity = entity->creature.target;
    both_in_party = 0;
    if ((targetEntity != NULL) && (targetEntity->creature.property_flags & ACTOR_PARTY_MEMBER)) {
        party_bit = entity->creature.property_flags & ACTOR_PARTY_MEMBER;
        both_in_party = party_bit != 0;
    }
    if (both_in_party == 0) {
        xp_award = distribute_experience_awards(entity);
    }
    defeated_property_flags = entity->creature.property_flags;
    if (!(defeated_property_flags & ACTOR_STAND_IN)) {
        if (!(defeated_property_flags & ACTOR_PARTY_MEMBER)) {
            targetState = entity->creature.target;
            if ((targetState != NULL) && ((s8)targetState->creature.species >= 0)) {
                message_start = get_unused_text_buffer();
                clear_byte_and_advance(expand_text_control_codes(
                    fullwidth_period, append_entity_display_text(
                                          entity, expand_text_control_codes(dungeon_defeat_reward_defeated_lead_message,
                                                                            message_start))));
                display_text_with_fullwidth_adjustment(message_start);
            }
        }
        if ((xp_award != 0) && (targetData = entity->creature.target, (targetData != NULL))) {
            if (targetData->creature.property_flags & ACTOR_PARTY_MEMBER) {
                if (!(entity->creature.property_flags & ACTOR_PARTY_MEMBER)) {
                    party_message = get_unused_text_buffer();
                    species_entry = monster_species_table[0];
                    message_start = party_message;
                    clear_byte_and_advance(expand_text_control_codes(
                        dungeon_defeat_reward_first_exp_tail_message,
                        format_fullwidth_decimal(
                            xp_award,
                            expand_text_control_codes(dungeon_defeat_reward_first_obtained_infix_message,
                                                      expand_text_control_codes(species_entry->name, message_start)))));
                } else {
                    return;
                }
            } else {
                if ((s8)targetData->creature.species < 0) {
                    return;
                }
                target_message = get_unused_text_buffer();
                message_start = target_message;
                clear_byte_and_advance(expand_text_control_codes(
                    dungeon_defeat_reward_second_exp_tail_message,
                    format_fullwidth_decimal(xp_award,
                                             expand_text_control_codes(
                                                 dungeon_defeat_reward_second_obtained_infix_message,
                                                 append_entity_display_text(entity->creature.target, message_start)))));
            }
            display_text_with_fullwidth_adjustment(message_start);
        }
    }
}

/* If the actor is a party Manoeva that has split, marks its other bodies to leave and counts them as pending
 * actions. */
void mark_linked_manoevas_to_leave(ActorRecord *owner_entity) {
    ActorRecord *node;
    ActorRecord *sentinel;
    u16 marked_count;
    u32 node_status;
    u32 incremented_count;

    if (owner_entity->creature.species == MONSTER_MANOEVA) {
        if (owner_entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            if (owner_entity->tail.scratch.manoeva.linked_child_count != 0) {
                sentinel = &dungeon_player_actor->actor;
                node = NODE_BODY(sentinel->creature.next_actor_header);
                if (node != sentinel) {
                    do {
                        if ((node->creature.species == MONSTER_MANOEVA) &&
                            (node->action_data.nodes[0] == NODE_HEADER(owner_entity))) {
                            incremented_count = g_dungeon_status.activity_counts.parts.pending_action_count + 1;
                            g_dungeon_status.activity_counts.parts.pending_action_count = incremented_count;
                            marked_count = pending_marked_actor_count;
                            node_status = node->creature.state_flags;
                            node->creature.turn_speed = 0;
                            incremented_count = marked_count + 1;
                            node_status |= ACTOR_LEAVE_PENDING;
                            pending_marked_actor_count = incremented_count;
                            node->creature.pending_turn_updates = 0;
                            node->creature.state_flags = node_status;
                        }
                        node = NODE_BODY(node->creature.next_actor_header);
                    } while (node != &dungeon_player_actor->actor);
                }
            }
        }
    }
}

/* Takes an actor out of play: a deployed familiar is saved to its record and leaves its slot; the monster
 * counts are updated. Returns the familiar's inventory entry, else 0. */
struct DungeonItemEntry *detach_record_and_update_slot_state(ActorRecord *actor) {
    s16 slot_type;
    DungeonGlobalStatus *counter_base;
    s32 record_index;
    s32 property_flags;
    s32 slot_index;
    PlayerRecord *player;
    DungeonItemEntry *entry;
    FamiliarRecord *saved;

    slot_type = 0;
    entry = NULL;
    end_actor_status_effects(actor, STATUS_GO_WILD);
    end_actor_status_effects(actor, STATUS_REVERSAL);
    end_actor_status_effects(actor, STATUS_DAMAGE_GUARD);
    if (!(actor->creature.property_flags & ACTOR_STAND_IN)) {
        mark_linked_manoevas_to_leave(actor);
        for (slot_index = 0; slot_index < 4; slot_index++) {
            player = (PlayerRecord *)primary_actor_record;
            if (player->actor.tail.player.familiars[slot_index] == actor) {
                actor->creature.property_flags &= ~ACTOR_PARTY_MEMBER;
                player->actor.tail.player.familiars[slot_index] = NULL;
                actor->creature.state_flags |= ACTOR_OUT_OF_ACTION;
                actor->creature.state_flags |= ACTOR_PLAYER_AWARE;
                entry = player->familiar_items[slot_index];
                entry->flags &= ~ITEM_IN_USE;
                ((PlayerRecord *)primary_actor_record)->familiar_items[slot_index] = NULL;
                slot_type = MONSTER_SLOT_FAMILIAR;
                record_index = entry->flags & FAMILIAR_RECORD_MASK;
                familiar_record_slots[record_index] = saved = &familiar_record_storage[record_index];
                __builtin_memcpy(saved, actor, sizeof(*saved));
                break;
            }
        }
    }
    if (slot_type == 0) {
        property_flags = actor->creature.property_flags;
        slot_type = MONSTER_SLOT_FAMILIAR;
        if (!(property_flags & ACTOR_PARTY_MEMBER)) {
            if (property_flags & ACTOR_BASE_PLAYER_SIDE) {
                counter_base = &g_dungeon_status;
                if (counter_base->monster_count != 0) {
                    counter_base->monster_count--;
                }
                slot_type = MONSTER_SLOT_SUMMONED;
            } else {
                DungeonGlobalStatus *dungeon_status;
                dungeon_status = &g_dungeon_status;
                if (dungeon_status->monster_count != 0) {
                    dungeon_status->monster_count--;
                }
                slot_type = MONSTER_SLOT_FLOOR;
            }
        }
    }
    if (!(actor->creature.property_flags & ACTOR_STAND_IN)) {
        decrement_monster_entry_count(actor->creature.species, slot_type);
    }
    return entry;
}
