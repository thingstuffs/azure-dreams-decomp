#include "common.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "sdk/memory.h"
#include "shared/action_log_codes.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/audio_commands.h"
#include "shared/def_table.h"
#include "shared/direction.h"
#include "shared/dungeon_effect_status.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/spell_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "engine/audio/sequence.h"
#include "engine/cd_commands.h"
#include "engine/entity.h"
#include "engine/entity/effect_slots.h"
#include "engine/entity/experience_data.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "engine/object.h"
#include "engine/scene.h"
#include "engine/scene/transition_audio_and_timing.h"
#include "engine/script.h"
#include "engine/text.h"
#include "engine/texture.h"
#include "engine/town.h"
#include "engine/util.h"
#include "dungeon/actor.h"
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/entity_spawn_load.h"
#include "dungeon/actor/object.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/globals.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item/category.h"
#include "dungeon/item/message.h"
#include "dungeon/item/message/buffer.h"
#include "dungeon/item/message/text.h"
#include "dungeon/item/state.h"
#include "dungeon/level.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/menu.h"
#include "dungeon/monster/tyrant/actions.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/player/familiar_record.h"
#include "dungeon/player/object.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/player/object/can_entity_gain_level.h"
#include "dungeon/player/object/experience.h"
#include "dungeon/player/state.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"
#include "dungeon/system/random_range.h"
#include "dungeon/system/restore_actor_script_data.h"
#include "dungeon/system/util.h"
#include "modules/dungeon_engine_dungeon_util_fragment_c05e4.h"
#include "modules/dungeon_engine_dungeon_util_fragment_c1094.h"
#include "slus.h"
#include "slus/data.h"
#include "town/player/overlay_height_data.h"

/* Shared routines of the dungeon: experience and levels, pending actions, the choice of abilities and targets, status
 * effects, spawning, messages, screen fades, items and random numbers.
 *
 * Proven to be one original file from raise_entity_level to display_actor_item_status_message: these two use one copy
 * of the same text on the disc, and the compiler shares a text only inside a file. For the routine before them and
 * those after them no border is known. */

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

#define ABILITY_SCAN_START_MASK 3
#define ABILITY_USE_ROLL_MASK 3
#define ABILITY_REPEAT_ROLL_MASK 0xF
#define TARGET_TIE_ROLL_MASK 3

/* copy_species_name_to_actor copies a fixed block and limits the visible species name separately. */
enum SpeciesNameLayout {
    SPECIES_NAME_TERMINATOR_INDEX = 8, /* End the default name here even if the copied block contains more text */
    SPECIES_NAME_COPY_BYTES = 12, /* Copy this many bytes from the species name into the actor record */
};

/* Copy the species' name into the actor's name and cut it off after eight bytes. */
void copy_species_name_to_actor(ActorRecord *actor) {
    const char *species_name;

    species_name = monster_species_table[0][actor->creature.species].name;
    __builtin_memcpy(actor->creature.name, species_name, SPECIES_NAME_COPY_BYTES);
    actor->creature.name[SPECIES_NAME_TERMINATOR_INDEX] = 0;
}

/* Tells whether HP is at most max HP divided by (half the level, rounded down, plus two). */
s16 check_scaled_value_threshold(ActorRecord *actor) {
    return (actor->creature.max_hp / ((actor->creature.level >> 1) + 2)) >= actor->creature.hp;
}

/* Return the first of the three ability slots whose spell has this status effect, or -1. */
s32 find_ability_slot_by_status_effect(ActorRecord *actor, u8 status_effect_id) {
    s32 slot_index;

    for (slot_index = 0; slot_index < ACTOR_ABILITY_COUNT; slot_index++) {
        if (actor->creature.abilities[slot_index].id != SPELL_NONE &&
            spell_definitions[actor->creature.abilities[slot_index].id].status_effect_id == status_effect_id) {
            return (s16)slot_index;
        }
    }
    return ABILITY_SLOT_NOT_FOUND;
}

/* Returns how many tiles the spell in an ability slot of the actor reaches. */
s32 get_ability_slot_range(ActorRecord *actor, s32 slot_index) {
    SpellDefinition *lookup_table = spell_definitions;
    return lookup_table[actor->creature.abilities[slot_index].id].range;
}

/* Computes a signed cyclic comparison score for two three-bit masks. */
s32 get_element_advantage(u16 left_mask, u16 right_mask) {
    u16 right_has_wind;
    s16 score;
    s16 left_bits;
    s32 masked_bit;

    score = 0;
    left_bits = left_mask;
    left_mask &= ACTOR_ELEMENT_FIRE;
    if (left_mask) {
        masked_bit = right_mask & ACTOR_ELEMENT_WIND;
        right_has_wind = masked_bit != 0;
        score = right_has_wind;
        masked_bit = right_mask & ACTOR_ELEMENT_WATER;
        if (masked_bit) {
            score = right_has_wind - 1;
        }
    }
    if (left_bits & ACTOR_ELEMENT_WATER) {
        masked_bit = right_mask & ACTOR_ELEMENT_FIRE;
        if (masked_bit) {
            score++;
        }
        masked_bit = right_mask & ACTOR_ELEMENT_WIND;
        if (masked_bit) {
            score--;
        }
    }
    masked_bit = left_bits & ACTOR_ELEMENT_WIND;
    if (!masked_bit) {
        return (s16)score;
    }
    masked_bit = right_mask & ACTOR_ELEMENT_WATER;
    if (masked_bit) {
        score++;
    }
    masked_bit = right_mask & ACTOR_ELEMENT_FIRE;
    if (masked_bit) {
        score--;
    }
    return (s16)score;
}

static __inline__ s32 position_delta_abs(u8 a, u8 b) {
    return __builtin_abs(a - b);
}

/* Return whether two positions share a row, column, or diagonal. */
s32 check_row_column_or_diagonal_alignment(SpriteFrameState *source_sprite, SpriteFrameState *target_sprite) {
    s32 aligned;
    s32 y_delta;
    s32 x_delta;

    x_delta = position_delta_abs(source_sprite->tile_x, target_sprite->tile_x);
    y_delta = position_delta_abs(source_sprite->tile_y, target_sprite->tile_y);

    aligned = 0;
    if ((x_delta == y_delta) || (x_delta == 0) || (y_delta == 0)) {
        aligned = 1;
    }
    return aligned;
}

/* Steps toward a target on a straight or diagonal line; returns 0 if a step in the source's facing direction is
 * blocked or has no floor (a cell without faces does not count), else 1. */
s32 check_tile_path_clear(ActorRecord *source, ActorRecord *target) {
    s32 step_y;
    s32 step_x;
    SpriteFrameState *source_pos;
    SpriteFrameState *target_pos;
    s32 source_facing;
    s32 tile_x;
    s32 tile_y;
    u16 height;
    s16 check_height;

    source_pos = NODE_HEADER(source)->sprite;
    target_pos = NODE_HEADER(target)->sprite;
    step_x = source_pos->tile_x - target_pos->tile_x;
    source_facing = (u16)source->creature.facing;
    if (step_x != 0) {
        if (step_x > 0) {
            step_x = 1;
        } else {
            step_x = -1;
        }
    }
    step_y = source_pos->tile_y - target_pos->tile_y;
    if (step_y != 0) {
        if (step_y > 0) {
            step_y = 1;
        } else {
            step_y = -1;
        }
    }
    tile_x = source_pos->tile_x;
    tile_y = source_pos->tile_y;
    height = source->creature.ground_height;

    while (tile_x != target_pos->tile_x ||
           tile_y != target_pos->tile_y) {
        s16 next_height;

        check_height = height;
        if (is_next_tile_blocked_or_without_floor(tile_origin(tile_x), tile_origin(tile_y), check_height,
                                                  source_facing) != 0) {
            return 0;
        }
        tile_x -= step_x;
        tile_y -= step_y;
        next_height = sample_terrain_surface_height(tile_center(tile_x),
                                                    tile_center(tile_y),
                                                    height - HEIGHT_STEP);
        if (next_height < check_height) {
            height = next_height;
        }
    }
    return 1;
}

/* Returns how many tiles a spell reaches. */
s32 get_spell_range(s16 spell_id) {
    SpellDefinition *entry = &spell_definitions[spell_id];
    return entry->range;
}

/* Selects a usable ability or adjacent attack and sets the angle toward the target. */
s32 choose_usable_ability_or_attack(ActorRecord *actor, ActorRecord *target, u16 *out_angle, s32 prefer_ability) {
    u16 rounding_or_tile_flags;
    s32 slots_checked;
    s16 selected_action;
    s16 best_score;
    s16 tiles_aligned;
    SpriteFrameState *caster_sprite;
    ActorRecord *self;
    SpriteFrameState *target_sprite;
    SpellDefinition *spell_def;
    s8 effect_id;
    s16 target_status_value;
    s16 ally_count_bits;
    s32 state_flags;
    s32 path_flags;
    s32 distance;
    s16 angle;
    s16 slot;
    s32 aim_kind;
    s16 steps;
    s16 x;
    s16 y;
    s32 score;
    s32 property_flags;
    s16 dir;

    selected_action = -1;
    best_score = -0x100;
    *out_angle = actor->creature.facing;
    self = actor;
    target_sprite = NODE_HEADER(target)->sprite;
    caster_sprite = NODE_HEADER(self)->sprite;
    if (abs(actor->creature.ground_height - target->creature.ground_height) >= ATTACK_HEIGHT_REACH) {
        return -1;
    }
    tiles_aligned = check_row_column_or_diagonal_alignment(caster_sprite, target_sprite);
    distance = get_tile_chebyshev_distance(target_sprite, caster_sprite);
    angle = get_rounded_facing_and_rounding_flag(caster_sprite->tile_x, caster_sprite->tile_y, target_sprite->tile_x,
                                                 target_sprite->tile_y, &rounding_or_tile_flags);
    *out_angle = angle;
    if (prefer_ability == TURN_PREFER_ATTACK && distance == 1) {
        if (check_diagonal_side_height(angle >> DIRECTION_SHIFT, caster_sprite->tile_x, caster_sprite->tile_y,
                                       actor->creature.ground_height - HEIGHT_STEP) != 0) {
            return TURN_ACTION_ATTACK;
        }
    }
    property_flags = actor->creature.property_flags;
    if (!(property_flags & ACTOR_ABILITY_ROLLED)) {
        actor->creature.property_flags = property_flags | ACTOR_ABILITY_ROLLED;
        if (get_tile_chebyshev_distance(&reference_tile_object, caster_sprite) < 0x11 &&
            ((actor->creature.property_flags & (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER)) ||
             !(self->action_state_flags & ACTION_ABILITY_WAS_ALLOWED) ||
             !(generate_random_value() & ABILITY_REPEAT_ROLL_MASK)) &&
            !(generate_random_value() & ABILITY_USE_ROLL_MASK) &&
            get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
            self->action_state_flags |= ACTION_ABILITY_WAS_ALLOWED | ACTION_ABILITY_ALLOWED;
        } else {
            self->action_state_flags &= ~ACTION_ABILITY_ALLOWED;
        }
    }
    if (self->action_state_flags & ACTION_ABILITY_ALLOWED) {
        slot = g_dungeon_status.turn_counter & ABILITY_SCAN_START_MASK;
        for (slots_checked = 0; slots_checked < ACTOR_ABILITY_COUNT; slots_checked++, slot++) {
            if (slot == ACTOR_ABILITY_COUNT) {
                slot = 0;
            }
            if (actor->creature.abilities[slot].id == SPELL_NONE) {
                continue;
            }
            spell_def = &spell_definitions[actor->creature.abilities[slot].id];
            effect_id = spell_def->status_effect_id;
            if ((u32)effect_id >= STATUS_FIRE_PROTECT) {
                continue;
            }
            target_status_value = get_entity_effect_value(&target->creature, effect_id);
            if (target_status_value != 0) {
                continue;
            }
            if (spell_def->range < distance) {
                continue;
            }
            score = get_element_advantage(spell_def->element_flags, actor->creature.property_flags);
            if ((s16)score <= best_score) {
                continue;
            }
            aim_kind = spell_def->aim;
            if (aim_kind != SPELL_AIM_LINE) {
                if (aim_kind == SPELL_AIM_NONE || aim_kind >= SPELL_AIM_LIMIT) {
                    continue;
                }
            } else {
                if (tiles_aligned == 0) {
                    continue;
                }
                x = caster_sprite->tile_x;
                y = caster_sprite->tile_y;
                dir = (*out_angle >> DIRECTION_SHIFT) & DIRECTION_MASK;
                for (steps = 0; steps < distance; steps++) {
                    get_offset_map_cell_value_and_flags(x, y, dir, &rounding_or_tile_flags);
                    state_flags = actor->creature.state_flags;
                    if (!(state_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                        path_flags = (s16)rounding_or_tile_flags;
                        if (state_flags & ACTOR_PLAYER_SIDE) {
                            ally_count_bits = path_flags & TILE_PLAYER_SIDE_COUNT_MASK;
                        } else {
                            ally_count_bits = path_flags & TILE_OTHER_SIDE_COUNT_MASK;
                        }
                        if (ally_count_bits != 0) {
                            break;
                        }
                    }
                    x += dir_step_x[dir];
                    y += dir_step_y[dir];
                }
                if (steps < distance) {
                    continue;
                }
            }
            best_score = score;
            selected_action = slot + TURN_ACTION_ABILITY_1;
        }
    }
    if (prefer_ability != TURN_PREFER_ATTACK && distance == 1) {
        if (check_diagonal_side_height((s16)*out_angle >> DIRECTION_SHIFT, caster_sprite->tile_x, caster_sprite->tile_y,
                                       actor->creature.ground_height - HEIGHT_STEP) != 0) {
            if (selected_action < 0) {
                selected_action = TURN_ACTION_ATTACK;
            }
        }
    }
    return selected_action;
}

/* Keep the player and the best other eligible target separately. With matching room indices, a candidate
 * must beat the current nonplayer distance limit. Save the first reachable neighbor with a different room
 * index at distance one and stop, even if that ties an earlier target. Return the nearer target or NULL
 * if neither qualifies. Among saved ties, the player wins if the other has ACTOR_MP_EMPTY or
 * if (turn_random + candidate->creature.town_monster_slot) & 3 is zero. This one-in-four
 * test reuses the player's random value for the turn and the candidate at loop exit. */
ActorRecord *choose_nearest_target_actor(SpriteFrameState *sprite, ActorRecord *actor, s32 score_limit) {
    ActorRecord *candidate;
    ActorRecord *base;
    ActorRecord *best;
    ActorRecord *player_candidate;
    s16 special_score;
    s16 best_score;
    SpriteFrameState *candidate_sprite;
    ObjectNodeHeader *next_link;
    s16 score;
    s32 special_cmp;
    s32 best_cmp;

    candidate = actor;
    best = NULL;
    player_candidate = best;
    special_score = 0x100;
    base = candidate;

    if ((s16)score_limit < 0) {
        best_score = -score_limit;
    } else {
        best_score = 0x100;
        if (sprite->room_index < 0) {
            best_score = score_limit;
        }
    }

    next_link = candidate->creature.next_actor_header;
    candidate = NODE_BODY(next_link);
    while (candidate != base) {
        ObjectNodeHeader *entry_link;
        if (check_entity_interaction_compatibility(base, candidate) != 0 &&
            check_actor_targetable(candidate) != 0) {
            candidate_sprite = NODE_HEADER(candidate)->sprite;
            if (sprite->room_index == candidate_sprite->room_index) {
                score = get_tile_chebyshev_distance(candidate_sprite, sprite);
                if (score < best_score) {
                    if (candidate == &dungeon_player_actor->actor) {
                        player_candidate = candidate;
                        special_score = score;
                    } else {
                        best = candidate;
                        best_score = score;
                    }
                }
            } else if (can_reach_adjacent_tile_at_height(sprite->tile_x,
                                                         sprite->tile_y,
                                                         base->creature.ground_height,
                                                         candidate_sprite->tile_x,
                                                         candidate_sprite->tile_y,
                                                         candidate->creature.ground_height) != 0) {
                if (candidate == &dungeon_player_actor->actor) {
                    player_candidate = candidate;
                    special_score = 1;
                } else {
                    best = candidate;
                    best_score = 1;
                }
                break;
            }
        }
        entry_link = candidate->creature.next_actor_header;
        candidate = NODE_BODY(entry_link);
    }

    if (player_candidate == NULL) {
        return best;
    }
    if (best == NULL) {
        best = player_candidate;
    } else {
        special_cmp = special_score;
        best_cmp = best_score;
        if (special_cmp == best_cmp) {
            if (best->creature.state_flags & ACTOR_MP_EMPTY) {
                best = player_candidate;
            } else if (!((dungeon_player_actor->turn_random + candidate->creature.town_monster_slot) &
                         TARGET_TIE_ROLL_MASK)) {
                best = player_candidate;
            }
        } else if (special_cmp < best_cmp) {
            best = player_candidate;
        }
    }
    return best;
}

/* Finds the first targetable actor in the room of tile (x, y) or within one tile of it, or returns NULL. */
ActorRecord *find_next_actor_in_room_or_adjacent(s32 x, s32 y, ActorRecord *end, ActorRecord *owner) {
    s32 search_room;
    s16 room_index;
    s32 target_x;
    ActorRecord *current;
    SpriteFrameState *current_sprite;
    s32 distance;
    s32 radius;
    s32 target_y;

    room_index = find_active_room_at_tile((u16)x, (u16)y);
    current = NODE_BODY(owner->creature.next_actor_header);
    if (current != end) {
        search_room = room_index;
        target_x = (s16)x;
        radius = 1;
        target_y = (s16)y;
        do {
            if (check_actor_targetable(current) != 0) {
                current_sprite = NODE_HEADER(current)->sprite;
                if (search_room == current_sprite->room_index && search_room >= 0) {
                    return current;
                }
                distance = target_x - current_sprite->tile_x;
                if (distance < 0) {
                    distance = -distance;
                }
                if (radius >= distance) {
                    distance = target_y - current_sprite->tile_y;
                    if (distance < 0) {
                        distance = -distance;
                    }
                    if (radius >= distance) {
                        return current;
                    }
                }
            }
            current = NODE_BODY(current->creature.next_actor_header);
        } while (current != end);
    }
    return NULL;
}

/* Returns 1 when either familiar has a pending combined action. */
s16 has_familiar_with_combined_action(void) {
    s32 index;
    s32 result;
    u16 action_flags;
    ActorRecord *familiar;

    for (index = COLLAR_SLOT_RED; index <= COLLAR_SLOT_BLUE; index++) {
        familiar = primary_actor_record->tail.player.familiars[index];
        if ((familiar != NULL) &&
            (action_flags = familiar->creature.action_flags, (action_flags & ACTOR_ACTION_PENDING) != 0) &&
            ((u32)((action_flags & ACTOR_ACTION_CODE_MASK) - TURN_ACTION_COMBINED_1) < 3U)) {
            result = 1;
            return result;
        }
    }

    result = 0;
    return result;
}

/* Picks the actor's ability with the highest effective level, ties by element advantage over element_mask. Returns
 * its action code, 5 to 7, or -1. */
s16 select_highest_level_ability_choice(ActorRecord *actor, u16 element_mask) {
    s16 selected_action;
    s16 best_score;
    s16 best_level;
    s32 count;
    s16 index;
    s16 effective_level;
    s16 score;

    selected_action = -1;
    best_score = -4;
    best_level = 0;
    count = 0;
    index = g_dungeon_status.turn_counter & ABILITY_SCAN_START_MASK;
    do {
        if (index == ACTOR_ABILITY_COUNT) {
            index = 0;
        }
        if (actor->creature.abilities[index].id != SPELL_NONE) {
            effective_level = actor->creature.abilities[index].effective_level;
            score = get_element_advantage(spell_definitions[actor->creature.abilities[index].id].element_flags,
                                          element_mask);
            if (best_level < effective_level) {
                best_level = effective_level;
                selected_action = index + TURN_ACTION_COMBINED_1;
                best_score = score;
            } else if (best_level == effective_level) {
                if (best_score < score) {
                    best_score = score;
                    selected_action = index + TURN_ACTION_COMBINED_1;
                }
            }
            count++;
        } else {
            count++;
        }
        index++;
    } while (count < ACTOR_ABILITY_COUNT);
    return selected_action;
}

/* Tells whether the actor may be targeted: it has HP left, is free and occupies its tile, and one on the
 * player's side does not stand on a holy beam tile. */
s16 check_actor_targetable(ActorRecord *actor) {
    u16 tile_flags;
    SpriteFrameState *sprite;

    if ((actor->creature.hp + actor->creature.hp_delta) > 0) {
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            sprite = NODE_HEADER(actor)->sprite;
            get_offset_map_cell_value_and_flags(sprite->tile_x - 1,
                                                sprite->tile_y, MAP_DIR_POS_X, &tile_flags);
            if (tile_flags & TILE_HOLY_BEAM) {
                return 0;
            }
        }
        if (!(actor->creature.state_flags & (ACTOR_UNAVAILABLE | ACTOR_LIFTED | ACTOR_THROW_ACTIVE))) {
            return get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0;
        }
        return 0;
    }
    return 0;
}

/* find_familiar_slot_index returns a saved familiar index or a failure marker. */
#define FAMILIAR_SLOT_NOT_FOUND (-1) /* No carried familiar entry points to this actor */

/* Finds the familiar slot referenced by a type-19 inventory record, or returns -1. */
s32 find_familiar_slot_index(ActorRecord *target) {
    s32 recordIndex;
    s32 requiredRecordType;
    void **slotTable;
    DungeonItemEntry *record;
    s32 slotIndex;

    recordIndex = 0;
    requiredRecordType = ITEM_KIND_FAMILIAR;
    slotTable = familiar_record_slots;
    record = GAME_STATE->items;
    while (recordIndex < CARRIED_ITEM_COUNT) {
        if (record->kind == requiredRecordType) {
            slotIndex = record->flags & FAMILIAR_RECORD_MASK;
            if (slotTable[slotIndex] == target) {
                return slotIndex;
            }
        }
        recordIndex++;
        record++;
    }
    return FAMILIAR_SLOT_NOT_FOUND;
}

/* Selects for the player what lies on the tile: a floor marker, else a floor object (nothing if it is one that
 * stays hidden), else a ground item. */
void select_floor_entry_under_player(SpriteFrameState *sprite, ActorRecord *actor) {
    s16 lookup_code;
    ActorRecord *owner;
    u32 map_index_bits, floor_index_bits;
    DungeonItemEntry *map_base;
    s16 floor_index, map_index;
    DungeonItemEntry *floor_entry;
    DungeonItemEntry *floor_base;
    DungeonItemEntry *map_entry;

    lookup_code = get_floor_marker_kind_at_tile(sprite->tile_x, sprite->tile_y);
    if (lookup_code != FLOOR_MARKER_NONE) {
        *(s16 *)&temporary_item_record = lookup_code | (ITEM_KIND_ELEVATOR << ITEM_KIND_SHIFT);
        ((PlayerRecord *)primary_actor_record)->selected_floor_entry = NULL;
        return;
    } else {
        map_index_bits =
            find_floor_object_at_tile_and_height(sprite->tile_x, sprite->tile_y, actor->creature.ground_height) << 16;
        map_index = map_index_bits >> 16;
        if (map_index >= 0) {
            map_base = floor_objects;
            map_entry = map_base + map_index;
            if (!(map_entry->flags & TRAP_STAYS_HIDDEN)) {
                *(u32 *)&temporary_item_record = *(u32 *)map_entry;
                ((PlayerRecord *)primary_actor_record)->selected_floor_entry = map_entry;
                return;
            }
            ((PlayerRecord *)primary_actor_record)->selected_floor_entry = NULL;
            return;
        }

        floor_index_bits =
            find_floor_item_at_tile_and_height(sprite->tile_x, sprite->tile_y, actor->creature.ground_height) << 16;
        floor_index = floor_index_bits >> 16;
        if (floor_index >= 0) {
            floor_base = dungeon_ground_items;
            floor_entry = &floor_base[floor_index];
            *(u32 *)&temporary_item_record = *(u32 *)floor_entry;
            ((PlayerRecord *)primary_actor_record)->selected_floor_entry = floor_entry;
            return;
        }

        owner = primary_actor_record;
        CLEAR_ITEM_ENTRY(&temporary_item_record);
    }
    ((PlayerRecord *)owner)->selected_floor_entry = NULL;
}

/* Return the temporary record unchanged for an elevator or higher kind. For lower kinds return the selected entry if present, otherwise clear and return the temporary record. */
DungeonItemEntry *get_selected_item_data(void) {
    DungeonItemEntry *stored_data;

    if (temporary_item_record.kind < ITEM_KIND_ELEVATOR) {
        stored_data = ((PlayerRecord *)primary_actor_record)->selected_floor_entry;
        if (stored_data != NULL) {
            return stored_data;
        }
        CLEAR_ITEM_ENTRY(&temporary_item_record);
    }
    return &temporary_item_record;
}

/*
 * Scans up to four floor-marker entries for the key pair and returns its value, stopping with zero
 * at the first value below two or on no match.
 */
s16 get_floor_marker_kind_at_tile(s16 tile_x, s16 tile_y) {
    s32 entryIndex;
    s16 marker_kind;

    for (entryIndex = 0; entryIndex < 4; entryIndex++) {
        marker_kind = dungeon_floor_marker_entries[entryIndex].kind;
        if (marker_kind < FLOOR_MARKER_ELEVATOR) {
            return FLOOR_MARKER_NONE;
        }
        if ((tile_x == dungeon_floor_marker_entries[entryIndex].x) &&
            (tile_y == dungeon_floor_marker_entries[entryIndex].y)) {
            return marker_kind;
        }
    }
    return FLOOR_MARKER_NONE;
}

/* Returns 1 if the next tile in the direction has a map face and is blocked or has no floor there; otherwise returns
 * 0. */
s16 is_next_tile_blocked_or_without_floor(u16 x, u16 y, s16 height, s16 direction_bits) {
    s16 flags_or_height;
    u16 offset_cell_x;
    u16 offset_cell_y;
    s32 cell_x;
    s32 cell_y;
    s32 direction;

    cell_x = x >> TILE_SHIFT;
    cell_y = y >> TILE_SHIFT;
    direction = (direction_bits >> DIRECTION_SHIFT) & DIRECTION_MASK;
    if (get_offset_map_cell_value_and_flags(cell_x, cell_y, direction, &flags_or_height) == CELL_KIND_EMPTY) {
        return 0;
    }
    if (flags_or_height & TILE_BLOCKED) {
        return 1;
    }

    offset_cell_x = dir_step_x[direction] + cell_x;
    offset_cell_y = dir_step_y[direction] + cell_y;
    flags_or_height = sample_terrain_surface_height(tile_center(offset_cell_x), tile_center(offset_cell_y),
                                                    height - HEIGHT_STEP);
    return flags_or_height > TERRAIN_NO_FLOOR;
}

/* Returns 1 if the tile at this position is blocked or has no floor for z, else 0; a map cell without a face gives
 * 0. */
s16 is_position_blocked_or_without_floor(u16 x, u16 y, s16 z) {
    s16 flags_or_height;
    u16 grid_x;
    u16 grid_y;

    grid_x = x >> TILE_SHIFT;
    grid_y = y >> TILE_SHIFT;
    if (get_offset_map_cell_value_and_flags(grid_x - 1, grid_y, MAP_DIR_POS_X, &flags_or_height) == CELL_KIND_EMPTY) {
        return 0;
    }
    if (flags_or_height & TILE_BLOCKED) {
        return 1;
    }

    flags_or_height = sample_terrain_surface_height(tile_center(grid_x), tile_center(grid_y), z - HEIGHT_STEP);
    return flags_or_height > TERRAIN_NO_FLOOR;
}

/* Checks whether the selected neighbor has a sampled height above 512. An effect that has a target passes everything. */
s16 check_enabled_neighbor_height(s32 world_x, s32 world_y, s16 world_z, u32 direction, ActorRecord *target) {
    u16 flags_or_height;
    u16 x_offset;
    u16 y_offset;
    u32 tile_x;
    s32 tile_y;
    u32 shifted_sector;
    s32 sector_arg;
    s32 call_x;
    u32 call_y;
    u16 sector;
    s16 height;
    s32 sample_z;
    u16 neighbor_x;
    u16 neighbor_y;

    tile_x = (u32)(world_x & 0xFFFF) >> TILE_SHIFT;
    tile_y = (u32)(world_y & 0xFFFF) >> TILE_SHIFT;
    shifted_sector = direction >> DIRECTION_SHIFT;
    sector_arg = shifted_sector & DIRECTION_MASK;

    if (target != NULL) {
        return 0;
    }
    call_x = tile_x;
    call_y = tile_y;
    sector = sector_arg;
    if (get_offset_map_cell_value_and_flags(call_x, call_y, sector_arg, &flags_or_height) == CELL_KIND_EMPTY) {
        return 0;
    }

    sample_z = (s16)(world_z - HEIGHT_STEP);
    x_offset = dir_step_x[sector];
    y_offset = dir_step_y[sector];
    neighbor_x = x_offset + tile_x;
    neighbor_y = y_offset + tile_y;
    height = sample_terrain_surface_height(tile_center(neighbor_x), tile_center(neighbor_y), sample_z);
    flags_or_height = height;
    return height > TERRAIN_NO_FLOOR;
}

/* With no target, return 1 if the tile has a map face but neither its centre nor the second probe finds a floor,
 * else 0. Along each axis where the point is 22 units or more off centre, the second probe lies one tile further to
 * that side. */
s16 is_over_floor_gap_without_target(u16 x, u16 y, s32 z, ActorRecord *target) {
    s16 flags_or_height;
    s16 center_result;
    s32 center_delta;
    s32 x_distance;
    u32 center_x_or_no_floor;
    s16 source_z;
    u32 center_y;
    u16 start_y;
    u16 start_x;
    s32 x_offset;
    s32 x_step;
    s32 y_offset;
    u32 probe_x;
    u32 probe_y;
    u32 cell;
    u32 cell_y;
    u32 tile_center_y;

    source_z = z;
    if (target == NULL) {
        cell = x >> TILE_SHIFT;
        probe_x = cell - 1;
        cell_y = y >> TILE_SHIFT;
        start_x = cell;
        start_y = cell_y;
        if (get_offset_map_cell_value_and_flags(probe_x, cell_y, MAP_DIR_POS_X, &flags_or_height) != CELL_KIND_EMPTY) {
            center_x_or_no_floor = tile_center(start_x);
            probe_x = center_x_or_no_floor & HALF_TILE_COORD_MASK;
            tile_center_y = tile_center(start_y);
            probe_y = tile_center_y & HALF_TILE_COORD_MASK;
            center_y = tile_center_y;
            center_result = sample_terrain_surface_height(probe_x, probe_y, z - HEIGHT_STEP);
            flags_or_height = center_result;
            z = center_x_or_no_floor;
            if (center_result > TERRAIN_NO_FLOOR) {
                center_delta = (s16)(center_x_or_no_floor - x);
                x_distance = (s16)center_delta;
                if (center_delta < 0) {
                    x_distance = 0 - x_distance;
                }
                x_offset = 0;
                if (x_distance >= 22) {
                    x_step = TILE_SIZE;
                    if (center_delta > 0) {
                        x_step = -TILE_SIZE;
                    }
                    x_offset = x_step;
                }
                center_delta = (s16)(center_y - y);
                y_offset = (s16)center_delta;
                if (center_delta < 0) {
                    y_offset = 0 - y_offset;
                }
                if (y_offset >= 22) {
                    y_offset = TILE_SIZE;
                    if (center_delta > 0) {
                        y_offset = -TILE_SIZE;
                    }
                } else {
                    y_offset = 0;
                }
                flags_or_height = sample_terrain_surface_height((z + x_offset) & 0xFFFF, (center_y + y_offset) & 0xFFFF,
                                                                source_z - HEIGHT_STEP);
                center_x_or_no_floor = flags_or_height > TERRAIN_NO_FLOOR;
                return center_x_or_no_floor;
            }
        }
    }
    return 0;
}

/* The signed status timer determines whether a new value cancels an existing effect. */
#define STATUS_VALUE_SIGN_BIT 0x80 /* Detect a change of sign that clears the matching status */

/* Renews a status in the four slots, or clears it if the timer is zero or of opposite sign. A status not yet there
 * is added with any value, zero too. Newly added sleep and paralysis end each other. With no free slot, the lowest
 * status id is dropped if the new id is lower still. Returns the slot, or -1 if nothing was stored. */
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 timer) {
    s16 min_id;
    s32 i;
    s32 status_type;

    min_id = 0x100;
    for (i = ACTOR_LAST_STATUS_SLOT; i >= 0; i--) {
        if (owner->creature.status[i].type == id) {
            if ((((u8)timer ^ (u8)owner->creature.status[i].timer) & STATUS_VALUE_SIGN_BIT) || timer == 0) {
                end_actor_status_effect(owner, owner->creature.status[i].type);
                owner->creature.status[i].type = STATUS_NONE;
                owner->creature.status[i].timer = 0;
            } else {
                owner->creature.status[i].timer = timer;
            }
            apply_actor_status_effect(owner, id);
            return i;
        }
    }
    for (i = ACTOR_LAST_STATUS_SLOT; i >= 0; i--) {
        status_type = owner->creature.status[i].type;
        if (status_type == STATUS_NONE) {
            if (id == STATUS_SLEEP) {
                end_actor_status_effects(owner, STATUS_PARALYSIS);
            } else if (id == STATUS_PARALYSIS) {
                end_actor_status_effects(owner, STATUS_SLEEP);
            }
            owner->creature.status[i].type = id;
            owner->creature.status[i].timer = timer;
            apply_actor_status_effect(owner, id);
            return i;
        }
        if (status_type < min_id) {
            min_id = status_type;
        }
    }
    if (min_id > id) {
        end_actor_status_effects(owner, min_id);
        return set_or_clear_actor_status_slot(owner, id, timer);
    }
    return -1;
}

/* Return whether any of the four spaced status bytes is zero. */
s32 has_empty_status_slot(ActorRecord *actor) {
    s32 status_index;

    for (status_index = ACTOR_LAST_STATUS_SLOT; status_index >= 0; status_index--) {
        if (actor->creature.status[status_index].type == STATUS_NONE) {
            return 1;
        }
    }
    return 0;
}

/* Run the four statuses for a turn: poison does its damage, and timed statuses count toward zero and end there. */
void advance_status_timers(ActorRecord *actor) {
    s32 slot_index;
    s8 status;
    s8 duration;
    s8 expired_status;
    for (slot_index = ACTOR_LAST_STATUS_SLOT; slot_index >= 0; slot_index--) {
        status = actor->creature.status[slot_index].type;
        if (status != STATUS_NONE) {
            if (status == STATUS_POISON) {
                apply_poison_damage(actor, NODE_HEADER(actor)->position);
            }
            duration = actor->creature.status[slot_index].timer;
            if (duration != 0) {
                if (duration > 0) {
                    actor->creature.status[slot_index].timer--;
                } else if (duration < 0) {
                    actor->creature.status[slot_index].timer++;
                }
                if (actor->creature.status[slot_index].timer == 0) {
                    expired_status = actor->creature.status[slot_index].type;
                    actor->creature.status[slot_index].type = STATUS_NONE;
                    end_actor_status_effect(actor, expired_status);
                }
            }
        }
    }
}

/* Apply immediate flags, occupancy changes or frog transformation, then recalculate stats. A stand-in given frog
 * status fades out instead. */
void apply_actor_status_effect(ActorRecord *actor, s16 status_type) {
    s32 clear_mask;
    s32 enable_clear_mask;
    s32 set_mask;
    s32 disable_clear_mask;
    SpriteFrameState **reset_slot;
    s32 updated_flags;
    s32 reset_index;
    SpriteFrameState *player_sprite;
    u8 tile_x;
    u8 tile_y;
    SpriteFrameState *target_sprite;

    switch (status_type) {
    case STATUS_SLEEP:
        actor->creature.state_flags |= ACTOR_ASLEEP;
        break;
    case STATUS_CONFUSION:
        actor->creature.state_flags |= ACTOR_CONFUSED;
        break;
    case STATUS_BLIND:
        actor->creature.state_flags = ((actor->creature.state_flags & ~ACTOR_PLAYER_AWARE) | ACTOR_BLIND);
        break;
    case STATUS_PARALYSIS:
        actor->creature.state_flags |= ACTOR_PARALYZED;
        break;
    case STATUS_POISON:
        actor->creature.state_flags |= ACTOR_POISONED;
        break;
    case STATUS_MAGIC_BIND:
        actor->creature.state_flags |= ACTOR_MAGIC_BOUND;
        break;
    case STATUS_CURSE:
        actor->creature.state_flags |= ACTOR_CURSED;
        break;
    case STATUS_ANGER:
        actor->creature.state_flags |= ACTOR_ANGRY;
        break;
    case STATUS_NO_TILE_OCCUPANCY:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, clear_mask);
        break;
    case STATUS_PLAYER_SIDE:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        enable_clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            enable_clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, enable_clear_mask);
        updated_flags = actor->creature.state_flags | ACTOR_PLAYER_SIDE;
        actor->creature.state_flags = updated_flags;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        set_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (updated_flags & ACTOR_PLAYER_SIDE) {
            set_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(tile_x, tile_y, set_mask);
        break;
    case STATUS_BRAINWASH:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        disable_clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            disable_clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, disable_clear_mask);
        actor->creature.state_flags &= ~ACTOR_PLAYER_SIDE;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        set_mask = TILE_OTHER_SIDE_COUNT_MASK;
        set_tile_flags_or_count_occupant(tile_x, tile_y, set_mask);
        break;
    case STATUS_FROG:
        set_packed_2bit_flag(MONSTER_FROG, CATALOG_MARK_AVAILABLE);
        if (actor->creature.property_flags & ACTOR_STAND_IN) {
            begin_actor_fade_out(actor, NODE_HEADER(actor)->position, NODE_HEADER(actor)->sprite,
                                 actor);
            return;
        }
        turn_actor_into_frog(actor);
        if (actor->creature.species != MONSTER_PLAYER) {
            break;
        }
        restore_player_control_callback(actor, actor);
        player_sprite = &reference_tile_object;
        player_sprite->frameTable = player_frog_direction_frames;
        select_sprite_source_entry(player_sprite,
                                   player_frog_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        reset_index = 3;
        reset_slot = sprite_resource_pointer_slots;
        reset_slot += 3;
        while (reset_index >= 0) {
            *reset_slot = NULL;
            reset_index -= 1;
            reset_slot -= 1;
        }
    }
    apply_entity_effects(&actor->creature);
}

/* Tries random free room tiles, then scans the floor, falling back to valid input coordinates or (1, 1). */
s16 select_dungeon_spawn_tile(u8 *x_out, u8 *y_out) {
    u16 tile;
    s16 areaIndex;
    s16 x;
    s16 y;
    s32 attempts;
    s32 result;
    DungeonFloorGenerationState *limits;

    attempts = 0x100;
    limits = &floor_generation_state;
    do {
        areaIndex = (u16)generate_random_value() % limits->room_count;
        if (dungeon_rooms[areaIndex].active != ROOM_INACTIVE) {
            x = (u32)(generate_random_value() & 0xFFFF) % dungeon_rooms[areaIndex].w;
            y = (u32)(generate_random_value() & 0xFFFF) % dungeon_rooms[areaIndex].h;
            x += dungeon_rooms[areaIndex].x;
            y += dungeon_rooms[areaIndex].y;
            if (get_offset_map_cell_value_and_flags(x - 1, y, MAP_DIR_POS_X, &tile) != CELL_KIND_EMPTY) {
                if ((tile & TILE_NO_SPAWN_MASK) == 0) {
                    result = areaIndex;
                    *x_out = x;
                    *y_out = y;
                    return result;
                }
            }
        }
        attempts--;
    } while (attempts > 0);

    for (y = 1; y < DUNGEON_INTERIOR_END; y++) {
        for (x = 1; x < DUNGEON_INTERIOR_END; x++) {
            if (get_offset_map_cell_value_and_flags(x - 1, y, MAP_DIR_POS_X, &tile) != CELL_KIND_EMPTY) {
                if ((tile & TILE_NO_SPAWN_MASK) == 0) {
                    result = 0;
                    *x_out = x;
                    *y_out = y;
                    return result;
                }
            }
        }
    }

    if (*x_out >= 1 && *x_out <= 62) {
        if (*y_out >= 1 && *y_out <= 62) {
            result = 0;
            return result;
        }
    }
    *x_out = 1;
    *y_out = 1;
    result = 0;
    return result;
}

static __inline__ void copy_actor_element_flags(ActorRecord *dest, ActorRecord *source) {
    dest->creature.property_flags &= ~ACTOR_ELEMENT_MASK;
    dest->creature.state_flags &= ~ACTOR_ELEMENT_MASK;
    dest->creature.property_flags |= source->creature.property_flags & ACTOR_ELEMENT_MASK;
    dest->creature.state_flags |= source->creature.state_flags & ACTOR_ELEMENT_MASK;
}

/* Replaces a familiar in stages: loads the new monster, carries the state over through a temporary actor and updates
 * the player's familiar, item and town records. Always returns 0. */
ActorRecord *load_and_replace_actor(SpriteFrameState *unused_sprite, ActorRecord *entity) {
    DungeonGlobalStatus *status = &g_dungeon_status;
    s32 pending_actions = (s16)status->activity_counts.parts.pending_action_count;
    ActorRecord *action_source;
    s16 familiar_slot;
    s16 view_direction;
    MonsterResourceSlot *resource_slot;
    ObjectNodeHeader *saved_next_header;
    ObjectNodeHeader *saved_previous_header;
    s32 global_flags;
    ActorRecord *template_recipient;
    s32 load_kind;
    ActorRecord *spawned;
    ActorRecord *replacement;
    ObjectNodeHeader *spawned_node;
    SpriteFrameState *actor_sprite;
    ActorRecord *player;
    DungeonItemEntry *familiar_item;
    ActorRecord *state_dst;
    SpawnFunc spawn;
    u8 *frames;

    if (pending_actions != 1) {
        return NULL;
    }
    if (has_enough_available_nodes(8) == 0) {
        return NULL;
    }

    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        switch (entity_load_phase) {
        case ENTITY_LOAD_BEGIN:
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_IDLE) {
                return NULL;
            }
            resource_slot = select_monster_resource_slot(entity->creature.species, MONSTER_SLOT_SUMMONED);
            if (resource_slot == NULL) {
                return NULL;
            }
            loaded_entity_sprite_resource = queue_cd_resource(entity->creature.species);
            load_monster_code_module(entity->creature.species, resource_slot, MONSTER_MODULE_QUEUE);
            entity_resource_read_complete = 0;
            Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &entity_resource_read_complete);
            entity_load_phase++;
            break;

        case ENTITY_LOAD_WAIT_FOR_READ:
            if (entity_resource_read_complete != 0) {
                prepare_resource_queue_sprites();
                entity_load_phase++;
                break;
            }
            return NULL;

        case ENTITY_LOAD_REPLACE:
            resource_slot = select_monster_resource_slot(entity->creature.species, MONSTER_SLOT_SUMMONED);
            if (resource_slot == NULL) {
                return NULL;
            }
            actor_sprite = NODE_HEADER(entity)->sprite;
            spawn = load_monster_code_module(entity->creature.species, resource_slot, MONSTER_MODULE_WAIT);
            spawned = spawn(MONSTER_SPAWN_HELPER | MONSTER_SPAWN_READY, actor_sprite->tile_x, actor_sprite->tile_y,
                            entity->creature.ground_height - 0x20);
            if (spawned == NULL) {
                return NULL;
            }
            action_source = entity;
            state_dst = spawned;
            saved_next_header = state_dst->creature.next_actor_header;
            saved_previous_header = state_dst->creature.previous_actor_header;
            memcpy(state_dst, entity, ACTOR_STATE_COPY_SIZE);
            spawned->creature.weapon = NULL;
            spawned->creature.shield = NULL;
            spawned->creature.next_actor_header = saved_next_header;
            spawned->creature.previous_actor_header = saved_previous_header;
            init_monster_from_stats(spawned, spawned->creature.species);

            template_recipient = spawned;
            actor_sprite = NODE_HEADER(spawned)->sprite;
            actor_sprite->scale_x = actor_sprite->scale_y = ONE;
            copy_actor_element_flags(spawned, entity);
            apply_actor_template_and_class(template_recipient, spawned->creature.species, NULL);
            copy_entity_record(spawned, &entity->creature);
            spawned->creature.property_flags &= ~ACTOR_PARTY_MEMBER;

            state_dst->action_callback.handler = action_source->action_callback.handler;
            state_dst->height_offset.v = action_source->height_offset.v;
            state_dst->sprite_direction = action_source->sprite_direction;
            state_dst->action_state_flags = action_source->action_state_flags;
            state_dst->action_id = action_source->action_id;
            state_dst->action_phase = action_source->action_phase;

            familiar_slot = find_player_familiar_slot(entity);
            player = primary_actor_record;
            player->tail.player.familiars[familiar_slot] = spawned;
            update_map_cell_flags_with_item_limit(actor_sprite->tile_x, actor_sprite->tile_y,
                                                  TILE_PLAYER_SIDE_COUNT_MASK);
            unlink_entity_node(spawned);
            spawned_node = NODE_HEADER(spawned);
            unlink_node(spawned_node);
            *(u32 *)&spawned_node->update_callback |= NODE_CALLBACK_RUNS;
            NODE_HEADER(entity)->flags |= NODE_REMOVE;
            entity_load_phase = ENTITY_LOAD_BEGIN;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return NULL;
        default:
            return NULL;
        }
    } else {
        switch (entity_load_phase) {
        case ENTITY_LOAD_BEGIN:
            load_kind = MONSTER_SLOT_FAMILIAR;
            resource_slot = select_monster_resource_slot(entity->creature.species - 1,
                                                         load_kind);
            if (resource_slot != NULL) {
                entity->creature.species--;
                set_packed_2bit_flag(entity->creature.species, CATALOG_MARK_AVAILABLE);
                sprite_resource_image_buffer = &resource_queue_image_buffer;
                loaded_entity_sprite_resource = begin_sprite_resource_load(
                    entity->creature.species, &sprite_resource_completion_flag);
                load_monster_code_module(entity->creature.species, resource_slot, MONSTER_MODULE_QUEUE);
                entity_resource_read_complete = 0;
                Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &entity_resource_read_complete);
            }
            entity_load_phase++;
            break;

        case ENTITY_LOAD_WAIT_FOR_READ:
            if (entity_resource_read_complete == 0) {
                return NULL;
            }
            if (loaded_entity_sprite_resource != NULL) {
                register_and_upload_sprite_resource(entity->creature.species, loaded_entity_sprite_resource);
            }

            entity_load_phase++;
            break;

        case ENTITY_LOAD_REPLACE:
            resource_slot = select_monster_resource_slot(entity->creature.species, MONSTER_SLOT_FAMILIAR);
            if (resource_slot == NULL) {
                return NULL;
            }
            actor_sprite = NODE_HEADER(entity)->sprite;
            spawn = load_monster_code_module(entity->creature.species, resource_slot, MONSTER_MODULE_WAIT);
            replacement = spawn(MONSTER_SPAWN_FAMILIAR, actor_sprite->tile_x, actor_sprite->tile_y,
                                entity->creature.ground_height - 0x20);
            if (replacement != NULL) {
                replacement->creature.property_flags |= ACTOR_PARTY_MEMBER;
                familiar_slot = find_player_familiar_slot(entity);
                player = primary_actor_record;
                familiar_item = ((PlayerRecord *)player)->familiar_items[familiar_slot];
                player->tail.player.familiars[familiar_slot] = replacement;
                familiar_item->subtype = entity->creature.species;
                familiar_record_slots[familiar_item->flags & FAMILIAR_RECORD_MASK] = replacement;

                actor_sprite = NODE_HEADER(replacement)->sprite;
                actor_sprite->scale_x = actor_sprite->scale_y = ONE;
                init_monster_from_stats(replacement, replacement->creature.species);
                template_recipient = replacement;
                copy_actor_element_flags(replacement, entity);
                apply_actor_template_and_class(template_recipient, replacement->creature.species, NULL);
                copy_entity_record(replacement, &entity->creature);

                if (replacement->creature.town_monster_slot < TOWN_MONSTER_COUNT) {
                    s32 table_index = replacement->creature.town_monster_slot;
                    u8 species = replacement->creature.species;
                    GAME_STATE->town_monsters[table_index].species = species;
                    GAME_STATE->town_monster_entries[table_index].subtype = species;
                }
                retain_spawn_resource(replacement->creature.species, MONSTER_SLOT_FAMILIAR);
                replay_actor_status_slots(replacement);
                replacement->creature.facing = entity->creature.facing;
                view_direction = VIEW_DIRECTION(replacement->creature.facing);
                frames = actor_sprite->frameTable;
                set_sprite_group_frame(actor_sprite, frames[view_direction],
                                       actor_sprite->frame_index);
                sprite_resource_image_buffer = &dungeon_resource_buffer.sheet;
                actor_sprite->flags &= ~SPRITE_FLIP_X;
                monster_replacement_complete = pending_actions;
                status->activity_counts.parts.pending_action_count--;
                NODE_SET_REMOVE(entity);
                global_flags = object_flag_block.flags;
                entity->height_offset.v = 0;
                object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
            }
            break;
        default:
            return NULL;
        }
    }
    return NULL;
}

enum StatusLabelIndex {
    /* Use label zero when the status scan finds no match after the monster MP and awareness checks */
    STATUS_LABEL_DEFAULT = 0,
    /* After the monster checks, test status 14 first and fall back to HP below one if its slot is absent */
    STATUS_LABEL_LAST_INDEX = STATUS_DEFEATED,
};
#define ITEM_KEY_SUBTYPE_MASK 0xFF
#define ITEM_KEY_MASK 0xFFFF
#define FLOOR_SPAWN_TABLE_COUNT 0x10
#define GAME_RAND_RESULT_MASK 0x7FFF

/* temporary_actor_count limits simultaneous temporary actors. */
#define TEMPORARY_ACTOR_LIMIT 0x20 /* Refuse another temporary actor once the counter reaches the limit */

/* Increment the counter up to 32 and report whether it advanced. */
s16 increment_bounded_counter(void) {
    if (temporary_actor_count < TEMPORARY_ACTOR_LIMIT) {
        temporary_actor_count++;
        return 1;
    }
    return 0;
}

/* Decrement the counter if it is nonzero. */
void decrement_bounded_counter(void) {
    if (temporary_actor_count != 0) {
        temporary_actor_count--;
    }
}

/* Send the low 16 bits of the value to SD_Call as a sound command and return its result; while a log is restored do
 * nothing and return 0. */
s32 play_sound_if_enabled(s32 sound_command) {
    s32 result;

    if (GAME_STATE->log.head.flags & LOG_RESTORE) {
        result = 0;
    } else {
        result = SD_Call(sound_command & 0xFFFF);
    }
    return result;
}

/* A Shift JIS lowercase trail byte differs from its uppercase counterpart by a fixed amount. */
/* Subtract the gap between lowercase and uppercase trail bytes to capitalize a letter */
#define FULLWIDTH_CASE_DELTA 0x21

/* When enabled, uppercase a fullwidth Latin letter after the ASCII prefix and process the text. */
s32 display_text_with_fullwidth_adjustment(s8 *text) {
    s8 *cursor;
    u8 trail_byte;

    if (!(GAME_STATE->log.head.flags & LOG_RESTORE)) {
        cursor = text;
        if (*text > 0) {
            do {
                cursor += 1;
            } while (*cursor > 0);
        }
        if ((u8)cursor[0] == FULLWIDTH_ALNUM_LEAD) {
            trail_byte = cursor[1];
            if ((u32)((trail_byte + 0x7F) & 0xFF) < 0x1AU) {
                cursor[1] = trail_byte - FULLWIDTH_CASE_DELTA;
            }
        }
        return queue_pool_service_script(text);
    }
    return 0;
}

/* Return the index of the first nonempty ability slot in the requested group, or -1. */
s16 find_ability_slot_by_group(ActorRecord *actor, s16 ability_id) {
    s32 index;

    for (index = 0; index < ACTOR_ABILITY_COUNT; index++) {
        u8 slot_ability_id = actor->creature.abilities[index].id;

        if (slot_ability_id != SPELL_NONE && (ability_id - 1) / 3 == (slot_ability_id - 1) / 3) {
            return index;
        }
    }
    return ABILITY_SLOT_NOT_FOUND;
}

/* Fades and pulses the effect and flashes the target's sprite; when the fade ends, puts that sprite back to
 * neutral color and removes the effect. */
void update_pulsing_effect_brightness(PulsingEffectWork *effect, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    s32 fade_step;
    s32 brightness;
    s32 pulse_scale;
    u16 tilt;
    SpriteFrameState *target_sprite;
    GameWork *global_state = &g_game_work;

    if (effect->phase == ELLIPSE_PULSE_BRIGHTEN) {
        if (global_state->frame_counter & 1) {
            brightness = effect->brightness >> 1;
        } else {
            effect->brightness += (192 - effect->brightness) / effect->timer;
            brightness = (u8)effect->brightness;
        }
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;

        effect->timer--;
        if (effect->timer <= 0) {
            effect->timer = 16;
            effect->phase++;
        }
    } else {
        if (global_state->frame_counter & 1) {
            sprite->color.word = 0;
        } else {
            fade_step = effect->brightness / effect->timer;
            effect->brightness -= fade_step;
            brightness = (u8)effect->brightness;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                brightness;
        }

        effect->timer--;
        if (effect->timer <= 0) {
            target_sprite = NODE_HEADER(effect->target)->sprite;
            target_sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
            target_sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
            target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            NODE_MARK_REMOVE(effect);
            return;
        }
    }

    effect->tick++;
    pulse_scale = (rsin(effect->tick << 9) >> 4) + ONE;
    sprite->scale_x = pulse_scale;
    sprite->scale_y = pulse_scale;

    tilt = -0x40;
    if (effect->tick & 1) {
        tilt = 0x40;
    }
    sprite->angle_z = tilt;

    brightness = ((effect->tick & 3) << 4) + 64;
    target_sprite = NODE_HEADER(effect->target)->sprite;
    target_sprite->color.c.r = brightness;
    target_sprite->color.c.g = brightness;
    target_sprite->color.c.b = brightness;
}

/* Creates a pulsing ellipse sprite for the given actor on the given position and plays its sound. Returns the node,
 * or 0 if none. */
void *create_textured_ellipse_effect(ObjectPosition *position, ActorRecord *target) {
    GpuRectBuffer texture_rect;
    ObjectNodeHeader *object;
    SpriteFrameState *render_data;
    PulsingEffectWork *effect;

    object = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = &update_pulsing_effect_brightness;
        register_node(object, project_sprite_chain);
        render_data = object->sprite;
        object->position = position;
        render_data->source = &pulsing_effect_ellipse_commands;
        render_data->scale_x = render_data->scale_y = ONE;
        effect = NODE_BODY(object);
        effect->target = target;
        effect->timer = 4;
        texture_rect.words[0] = RECT_WORD(832, 384);
        texture_rect.words[1] = RECT_WORD(64, 64);
        draw_textured_ellipse(&pulsing_effect_ellipse_parameters, &texture_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        play_sound_if_enabled(AUDIO_DAMAGE_RETURN);
    }
    return object;
}

/* Values of FloorLabelTransitionBody.phase. */
enum FloorLabelPhase {
    FLOOR_LABEL_SLIDE_IN = 0, /* Slide in from the right and shrink from double width to normal over 24 ticks */
    FLOOR_LABEL_HOLD = 1, /* Keep the label in place for 48 ticks or until a button press, then start the fade */
    FLOOR_LABEL_FADE = 2, /* Fade all three color channels to black over 32 ticks and remove the label */
};

/* Interpolate effect values, hold briefly, then fade the colors and mark completion. */
void update_effect_position_and_scale_transition(FloorLabelTransitionBody *transition, ObjectPosition *position,
                                                 SpriteFrameState *sprite) {
    s16 divisor;
    s16 state;
    u16 scale_x;

    state = transition->phase;
    if (state == FLOOR_LABEL_SLIDE_IN) {
        position->x.w.i += (transition->target_x - position->x.w.i) / transition->ticks_left;

        scale_x = sprite->scale_x;
        divisor = transition->ticks_left;
        sprite->scale_x =
            scale_x + ((ONE - scale_x) / divisor);

        transition->ticks_left--;
        if (transition->ticks_left <= 0) {
            transition->ticks_left = 48;
            sprite->scale_x = ONE;
            transition->phase++;
        }
    } else if (state == FLOOR_LABEL_HOLD) {
        if (g_game_work.controller.pressed != 0) {
            transition->ticks_left = 0;
        }

        transition->ticks_left--;
        if (transition->ticks_left <= 0) {
            transition->ticks_left = 32;
            transition->phase++;
        }
    } else {
        sprite->color.c.b -= sprite->color.c.b / transition->ticks_left;
        sprite->color.c.g -= sprite->color.c.g / transition->ticks_left;
        sprite->color.c.r -= sprite->color.c.r / transition->ticks_left;

        transition->ticks_left--;
        if (transition->ticks_left <= 0) {
            NODE_MARK_REMOVE(transition);
        }
    }
}

/* Always allow fast turns on restore. Otherwise block them during scripts or playback, when menus are blocked, or
 * when an enemy within four tiles on both axes has neither the asleep nor the MP-empty flag. */
s32 check_fast_turn_allowed(void) {
    u16 log_flags;
    SpriteFrameState *origin_coords;
    PlayerRecord **entry_addr;
    ActorRecord *entry;
    ActorRecord *first_entry;
    SpriteFrameState *entry_coords;

    entry_addr = &dungeon_player_actor;
    log_flags = GAME_STATE->log.head.flags;
    entry = &(*entry_addr)->actor;
    if (log_flags & LOG_RESTORE) {
        return 1;
    }
    if (log_flags & (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) {
        return 0;
    }
    if (dungeon_floor_flags & FLOOR_MENU_BLOCKED) {
        return 0;
    }

    origin_coords = &reference_tile_object;
    first_entry = entry;
    do {
        if (!(entry->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP | ACTOR_PLAYER_SIDE))) {
            s32 x_distance;
            s32 y_distance;

            entry_coords = NODE_HEADER(entry)->sprite;
            x_distance = abs(origin_coords->tile_x - entry_coords->tile_x);
            if (x_distance < 5) {
                y_distance = abs(origin_coords->tile_y - entry_coords->tile_y);
                if (y_distance < 5) {
                    return 0;
                }
            }
        }
        entry = NODE_BODY(entry->creature.next_actor_header);
    } while (entry != first_entry);

    return 1;
}

/* Copy the 16-bit floor turn count into the game state's 32-bit saved counter. */
void store_dungeon_turn_counter(void) {
    GAME_STATE->saved_turn_counter = g_dungeon_status.turn_counter;
}

/* Counts 16 ticks, then ends one pending action and removes the node. */
void finish_pending_action_after_delay(TimedStatusObjectBody *counter) {
    counter->tick_count++;
    if (counter->tick_count >= 16) {
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(counter);
    }
}

/* Creates a timer object and counts it as a pending action; finish_pending_action_after_delay ends both. */
void create_pending_action_delay(void) {

    alloc_flagged_object_node(0)->update_callback = &finish_pending_action_after_delay;
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}

/* Applies damage capped to leave one HP and displays the hit effect when applicable. */
void apply_poison_damage(ActorRecord *entity, ObjectPosition *effect_pos) {
    s32 current_hp;
    s32 damage;

    if ((entity->creature.state_flags & ACTOR_POISONED) && ((entity->creature.hp + entity->creature.hp_delta) >= 2)) {
        entity->creature.movement_facing = entity->creature.facing + ANGLE_HALF_TURN;
        damage = (entity->creature.max_hp + 15) / 16;
        current_hp = entity->creature.hp + entity->creature.hp_delta;
        if ((current_hp - damage) <= 0) {
            damage = current_hp - 1;
        }
        if (damage != 0) {
            entity->creature.state_flags &= ~ACTOR_HURT_BY_EFFECT;
            if (!(NODE_HEADER(entity)->sprite->flags & SPRITE_OFFSCREEN)) {
                create_actor_value_popup(POPUP_NUMBER | POPUP_PALETTE_DAMAGE, entity, damage, POPUP_FADE_OUT);
                entity->creature.hp_delta -= damage;
                spawn_randomized_particle_burst(effect_pos->x.w.i, effect_pos->y.w.i, effect_pos->z.w.i - 8,
                                                POISON_PARTICLE_RGB, BLEND_ADD, BURST_SOUND_ON);
                return;
            }
            entity->creature.hp -= damage;
        }
    }
}

/* Puts the item on the floor at or near the actor's tile, or loses it when there is no room, clears its item slot and
 * ends one pending action. */
void place_actor_item(ActorRecord *actor, struct DungeonItemEntry *item) {
    ObjectPosition *position;

    position = NODE_HEADER(actor)->position;
    place_item_at_valid_floor_position((u16)position->x.w.i >> TILE_SHIFT,
                                       (u16)position->y.w.i >> TILE_SHIFT,
                                       position->z.w.i,
                                       get_item_icon(item->kind, item->subtype), item);
    play_sound_if_enabled(AUDIO_PUT_DOWN);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
}

/* Advance a rectangle's right edge toward 320 and queue it for rendering. */
s32 draw_expanding_screen_rectangle(ExpandingScreenRectangleBody *body, ObjectPosition *unused_position,
                                    SpriteFrameState *unused_sprite) {
    s16 frames_left;
    DisplayFlatPacket *quad;
    DR_MODE *draw_mode;
    GpuContext *render_ctx;
    GpuContext **render_ctx_ref;

    render_ctx = g_game_work.draw_buffer;
    draw_mode = render_ctx->packetCursor;
    render_ctx->packetCursor = draw_mode + 1;
    quad = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = quad + 1;
    render_ctx_ref = &g_game_work.draw_buffer;
    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, body->tpage, NULL);
    /* The color and command share a word. SetPolyF4 sets the command byte below. */
    quad->color.word = body->color;
    SetPolyF4((POLY_F4 *)quad);
    SetSemiTrans(quad, GPU_SEMITRANS_ON);
    /* The two left corners are stored as whole words. */
    quad->xy2.word = 0xE00000;
    quad->xy0.word = 0;
    quad->xy1.parts.y = 0;
    quad->xy3.parts.y = OVERLAY_BUFFER_HEIGHT;
    frames_left = --body->frames_left;
    if (frames_left > 0) {
        s32 x_delta = 320 - body->right_x;
        body->right_x += x_delta / frames_left;
    } else {
        body->frames_left = 0;
        body->right_x = 320;
    }
    quad->xy1.parts.x = quad->xy3.parts.x = body->right_x;
    AddPrim(&(*render_ctx_ref)->orderTag[body->order_index], quad);
    AddPrim(&(*render_ctx_ref)->orderTag[body->order_index], draw_mode);
    return 0;
}

/* If the floor exit's screen rectangle exists, sets it to full white with subtractive blending and order index 1. */
void configure_shared_fade_primitive(void) {
    ExpandingScreenRectangleBody *settings;

    if (floor_exit_screen_rectangle != NULL) {
        settings = NODE_BODY(floor_exit_screen_rectangle);
        settings->color = COLOR_WHITE;
        settings->tpage = BLEND_SUBTRACT;
        settings->order_index = 1;
    }
}

/* Create the expanding screen rectangle, drawn by draw_expanding_screen_rectangle, with six frames to run. Return it,
 * or 0 if no node. */
ObjectNodeHeader *create_expanding_screen_rectangle(void) {
    ObjectNodeHeader *object;
    ExpandingScreenRectangleBody *rectangle;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        register_node(object, &draw_expanding_screen_rectangle);
        rectangle = NODE_BODY(object);
        rectangle->frames_left = 6;
        rectangle->order_index = 0x10;
    }
    return object;
}

/* Raises the full-screen gray intensity to 255 and marks the scene covered when time runs out. Whenever the map
 * backdrop is absent, clears that mark and requests removal of the ramp. */
void update_timed_intensity_ramp(GrayscaleRampBody *ramp) {
    s16 ticks_left;

    ticks_left = --ramp->ticks_left;
    if (ticks_left > 0) {
        ramp->intensity += (COLOR_CHANNEL_MAX - ramp->intensity) / ticks_left;
    } else {
        ramp->intensity = COLOR_CHANNEL_MAX;
        ramp->ticks_left = 0;
        dungeon_floor_flags |= FLOOR_SCENE_COVERED;
    }
    if (!(dungeon_floor_flags & FLOOR_MAP_BACKDROP)) {
        dungeon_floor_flags &= ~FLOOR_SCENE_COVERED;
        NODE_SET_REMOVE(ramp);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Queue the full-screen grayscale quad and its draw mode at ordering table slot 16 plus the supplied index. */
s32 draw_fullscreen_grayscale_quad(GrayscaleRampBody *ramp, ObjectPosition *unused_position,
                                   SpriteFrameState *unused_sprite) {
    GpuContext *arena;
    DR_MODE *draw_mode;
    DisplayFlatPacket *quad;
    s16 color;

    arena = g_game_work.draw_buffer;
    draw_mode = arena->packetCursor;
    arena->packetCursor = draw_mode + 1;
    arena = g_game_work.draw_buffer;
    quad = arena->packetCursor;
    arena->packetCursor = quad + 1;

    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, BLEND_SUBTRACT, NULL);

    color = ramp->intensity;
    quad->color.word = color | (color << 8) | (color << 16);
    SetPolyF4((POLY_F4 *)quad);
    SetSemiTrans(quad, GPU_SEMITRANS_ON);

    quad->xy1.word = 0x140;
    quad->xy0.word = 0;
    quad->xy2.word = 0xE00000;
    quad->xy3.word = 0xE00140;

    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + ramp->order_index], quad);
    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + ramp->order_index], draw_mode);
    return 0;
}

/* Create an eight-tick full-screen grayscale ramp drawn at ordering table slot 16 plus the argument. Return the
 * node or null. */
void *create_fullscreen_grayscale_ramp(s16 order_index) {
    ObjectNodeHeader *object;
    GrayscaleRampBody *ramp;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = &update_timed_intensity_ramp;
        register_node(object, &draw_fullscreen_grayscale_quad);
        ramp = NODE_BODY(object);
        ramp->ticks_left = 8;
        ramp->order_index = order_index;
    }
    return object;
}

/* Tells that the item was fed to the actor (message_kind 0x15) or hit it. */
void show_item_feeding_or_hit_message(struct ActorRecord *entity, struct DungeonItemEntry *item, s32 message_kind) {
    void *message;

    message = get_unused_text_buffer();
    if ((s16)message_kind == ITEM_ACTION_ON_FAMILIAR) {
        clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(
            fullwidth_period, append_entity_display_text(
                                  entity, expand_text_control_codes(dungeon_item_fed_first_infix_message,
                                                                    append_item_name_with_value(item, message))))));
    } else {
        clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(
            fullwidth_period, append_entity_display_text(
                                  entity, expand_text_control_codes(dungeon_item_hits_infix_message,
                                                                    append_item_name_with_value(item, message))))));
    }
    display_text_with_fullwidth_adjustment(message);
}

/* Put the item text before the actor's display name and end the message with a 16-frame wait command. */
void display_actor_item_status_message(struct ActorRecord *actor, struct DungeonItemEntry *item) {
    void *message_start;
    u8 *text_cursor;
    u8 *text_end;

    text_end = append_item_name_with_value(item, text_cursor = get_unused_text_buffer());
    message_start = text_cursor;
    text_cursor = text_end;
    clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(
        fullwidth_period, append_entity_display_text(
                              actor, expand_text_control_codes(dungeon_item_fed_second_infix_message, text_cursor)))));
    display_text_with_fullwidth_adjustment(message_start);
}

/* Passes dungeon_trap_did_not_work_message to display_formatted_context_message by address. */
void display_trap_did_not_work_message(void) {
    display_formatted_context_message(dungeon_trap_did_not_work_message);
}

/* Returns an actor's status label: for monsters, empty MP and then unawareness of the player come first, otherwise
 * the active status with the highest ID up to 14. */
char *select_status_text(ActorRecord *actor) {
    s32 state_result;
    s32 state_index;
    s32 speed_status;
    char *selected_value;

    if (actor->creature.species != MONSTER_PLAYER) {
        if (actor->creature.mp == 0) {
            selected_value = empty_mp_actor_status_label;
            return selected_value;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            selected_value = unaware_actor_status_label;
            return selected_value;
        }
    }
    state_index = STATUS_LABEL_LAST_INDEX;
    speed_status = STATUS_SPEED;
    for (; state_index >= 0; state_index--) {
        state_result = get_entity_effect_value(&actor->creature, (s8)state_index);
        if (state_result > 0) {
            if (state_index == speed_status) {
                selected_value = positive_status_7_label;
                return selected_value;
            }
        }
        if (state_result != 0) {
            selected_value = actor_status_label_table[state_index];
            return selected_value;
        }
    }
    selected_value = actor_status_label_table[STATUS_LABEL_DEFAULT];

    return selected_value;
}

/* Gives up an item's familiar: updates its town record, takes it off the floor if out and clears the item. Returns
 * its town or familiar slot. */
s32 release_familiar_and_clear_item(DungeonItemEntry *familiar_item, s32 extra_cleanup) {
    s32 tile_mask;
    s32 index;
    void **object_slot;
    void **object_table;
    ActorRecord *familiar;
    SpriteFrameState *sprite;
    u8 tile_x;
    u8 tile_y;

    object_table = familiar_record_slots;
    index = familiar_item->flags & FAMILIAR_RECORD_MASK;
    object_slot = &object_table[index];
    familiar = *object_slot;
    *object_slot = NULL;
    index = familiar->creature.town_monster_slot;

    if (index < TOWN_MONSTER_COUNT) {
        familiar->creature.taken_from_hut = 0;
        build_entity_slot_snapshot(&GAME_STATE->town_monsters[index], familiar);
    }

    if (familiar_item->flags & ITEM_IN_USE) {
        index = find_player_familiar_slot(familiar);
        if (index >= 0) {
            dungeon_player_actor->actor.tail.player.familiars[index] = NULL;
            dungeon_player_actor->familiar_items[index] = NULL;
        }

        if (get_entity_effect_value(&familiar->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            sprite = NODE_HEADER(familiar)->sprite;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (familiar->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        }

        if (extra_cleanup != RELEASE_SLOT_SKIP_DETACH) {
            detach_record_and_update_slot_state(familiar);
        }
        unlink_entity_node(familiar);
        NODE_MARK_REMOVE(familiar);
    }

    clear_item_slot(familiar_item);
    return index;
}

/* Sets the music hold for the floor change on the first visit, or when the next story floor is in the same group
 * of five. Returns 1 if set, else 0. */
s32 set_music_hold_for_floor_change(void) {
    GameState *state = GAME_STATE;
    s32 mode;
    s32 dungeon_floor;

    mode = state->dungeon_mode_state;
    scene_music_hold = SCENE_MUSIC_FREE;
    if (mode == DUNGEON_MODE_FIRST_VISIT || (mode == DUNGEON_MODE_STORY &&
                                             (dungeon_floor = state->dungeon_floor,
                                              dungeon_floor / 5 == (dungeon_floor + 1) / 5))) {
        scene_music_hold = SCENE_MUSIC_HOLD;
        return 1;
    }
    return 0;
}

/* Outside scripted scenes, if menus are unblocked, clear any pending dungeon event and subtract it from the action
 * count. Run the actor restoration script and clear pending script values. */
void restore_actor_script_when_unblocked(void) {
    if (!(dungeon_floor_flags & FLOOR_MENU_BLOCKED) && !(system_update_flags & LOG_SCRIPTED_SCENE)) {
        if (dungeon_event_pending_flag != 0) {
            dungeon_event_pending_flag = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        call_script(restore_actor_script);
        clear_script_pending_values();
    }
}

/* Treat 255 as 30, shift the input right two bits and add a random value from 0 to 3. */
s32 get_random_scaled_value(s16 input_value) {
    s16 adjusted_value;

    adjusted_value = input_value;
    if (input_value == SPELL_VARIANT_MAGIC_BALL) {
        adjusted_value = 0x1E;
    }
    return (adjusted_value >> 2) + (generate_random_value() & 3);
}

/* Save and clear bit 4 of the current record flags. */
void save_and_clear_actor_blind_flag(void) {
    saved_actor_blind_flag = (dungeon_player_actor->actor.creature.state_flags >> 4) & 1;
    dungeon_player_actor->actor.creature.state_flags &= ~ACTOR_BLIND;
}

/* Restore bit 4 of the current record flags when it was saved as set. */
void restore_actor_blind_flag(void) {
    if (saved_actor_blind_flag != 0) {
        dungeon_player_actor->actor.creature.state_flags |= ACTOR_BLIND;
    }
}

/* Counts the carried items of this kind and id. */
s16 count_carried_items(s32 item_kind, s32 item_id) {
    s32 match_count;
    s32 entry_index;
    s32 packed_value;

    packed_value = (item_kind << ITEM_KIND_SHIFT) | (item_id & ITEM_KEY_SUBTYPE_MASK);
    match_count = 0;
    entry_index = CARRIED_ITEM_LAST_INDEX;
    packed_value &= ITEM_KEY_MASK;
    do {
        /* BUG: the scan covers all 20 entries, and empty item_list slots hold null, so retail reads the halfword
         * at address 0 for each. Harmless on the console: the low 64 KB is mapped kernel RAM, so the load does not
         * fault. */
        if (*(u16 *)GAME_STATE->item_list[entry_index] == packed_value) {
            match_count++;
        }
        entry_index--;
    } while (entry_index >= 0);
    return match_count;
}

/* Whether the player has the item: 1 if it is among the 64 stored at home, else the number of carried ones. */
s16 player_has_item(s32 item_kind, s32 item_id) {
    s32 packedBytes = item_kind << ITEM_KIND_SHIFT;
    s32 remainingEntries;
    s32 searchKey;
    DungeonItemEntry *entry;

    packedBytes |= item_id & ITEM_KEY_SUBTYPE_MASK;
    remainingEntries = 63;
    searchKey = packedBytes & ITEM_KEY_MASK;
    entry = &GAME_STATE->storage_items[63];

    while (1) {
        if (*(u16 *)entry == searchKey) /* kind and subtype as one halfword */
            return 1;
        if (--remainingEntries < 0)
            break;
        entry--;
    }
    return count_carried_items(item_kind & 0xFF, item_id & 0xFF);
}

/* Goes through the 16 entries of the spawn table, making each entry's monster and removing it at once, then tries
 * to place four to eight monsters from random entries. */
void spawn_initial_floor_monsters(void) {
    s32 repeat_count;
    s32 call_index;

    repeat_count = random_dungeon_range_16(4, 8);
    for (call_index = 0; call_index < FLOOR_SPAWN_TABLE_COUNT; call_index++) {
        s16 spawn_mode = call_index + FLOOR_SPAWN_FIXED_BASE;

        spawn_floor_monster_from_table(spawn_mode);
    }
    call_index = 0;
    if (call_index < repeat_count) {
        do {
            spawn_floor_monster_from_table(FLOOR_SPAWN_INITIAL);
            call_index += 1;
        } while (call_index < repeat_count);
    }
}

/* Clears the item mark of the egg with subtype 1. */
void clear_fixed_item_mark_flag(void) {
    s8 item_key[2];

    item_key[0] = MONSTER_HIKEWNE;
    item_key[1] = ITEM_KIND_EGG;
    unmark_selected_item(&item_key[0]);
}

/* Restores item flag 0x400 across the item category table from the RAM bitmap, then calls clear_fixed_item_mark_flag. */
void restore_marked_item_flags(void) {
    ItemCategory *group;
    s32 group_index;
    s32 item_index;
    s32 clear_mask;

    group_index = 0;
    clear_mask = ~ITEM_NAME_UNKNOWN;
    for (; group_index < ITEM_MARK_GROUP_COUNT; group_index++) {
        group = &item_category_groups[group_index];
        for (item_index = 0; item_index < group->count; item_index++) {
            group->records.full[item_index].flags &= clear_mask;
            if ((GAME_STATE->item_mark_bits[group_index * 8 + item_index / 8] >> (item_index & 7)) & 1) {
                group->records.full[item_index].flags |= ITEM_NAME_UNKNOWN;
            }
        }
    }
    clear_fixed_item_mark_flag();
}

/* Advances the phase and sets all three color channels to the same intensity. */
void update_sine_pulse_color(SinePulseBody *phase_state, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 phase;
    s8 intensity;

    phase = ++phase_state->phase;
    intensity = (rsin(phase << 6) >> 7) + 0x60;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
}

/* Adds 0, step, 2 * step and so on to the X offsets of a sprite's parts, up to and including the last part, marked by
 * negative flags. */
void stagger_sprite_x_offsets_by_step(SpritePartTexture *command, s16 step) {
    s32 index;

    index = 0;
    for (;;) {
        command->offset_x += index * step;
        if (command->flags < 0) {
            return;
        }
        index++;
        command++;
    }
}

/* Create a pulsing, additive text sprite at (60, 64) with 1.5x scale and staggered glyphs. */
void *create_pulsing_effect_object(void) {
    SpriteFrameState *sprite_state;
    SpritePartTexture *glyphs;
    SinePulseBody *label;
    SinePulseNode *node;
    ObjectPosition *position;
    CommandSlot *glyph_start;

    node = (SinePulseNode *)alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (node != NULL) {
        position = node->header.position;
        sprite_state = node->header.sprite;
        label = &node->body;
        position->x.w.i = 60;
        position->y.w.i = 64;
        label->batch.projection_mode = 1;
        sprite_state->scale_x = sprite_state->scale_y = ONE * 3 / 2;
        node->header.update_callback = update_sine_pulse_color;
        register_node(&node->header, transform_linked_quad_batches);
        glyphs = label->glyphs;
        label->batch.commands = label->command_list;
        label->batch.tints = &label->glyph_color;
        glyph_start = decode_fullwidth_text(glyphs, pulsing_effect_text, GLYPH_BASE_STYLE);
        node->body.command_list[0] = COMMAND_SLOT_WITH_NOTICE(glyph_start);
        offset_record_coordinates(glyphs, 168, (s16)((0 - glyphs->offset_y) + 8));
        stagger_sprite_x_offsets_by_step(glyphs, 4);
        set_record_flags_and_negate_x(glyphs, DISPLAY_FACING_TEST);
        or_record_list_tpage_flags(glyphs, BLEND_ADD);
        or_record_list_code_flags(glyphs, GPU_CODE_SEMI_TRANS);
        node->body.glyph_color.word = COLOR_NEUTRAL;
        node->body.command_list[1] = NULL;
    }
    return node;
}

/* Advances the random seed and returns a 15-bit random value. */
s32 generate_random_value(void) {
    u32 next_seed;

    next_seed = (g_game_work.randSeed * 0x41C64E6D) + 0x3039;
    g_game_work.randSeed = next_seed;
    return (next_seed >> 16) & GAME_RAND_RESULT_MASK;
}

/* Saves or restores the random seed according to the low 16 bits of save_seed. */
void save_or_restore_random_seed(s32 save_seed) {
    GameWork *rng_state = &g_game_work;
    s32 save_flag = save_seed << 16;

    if (save_flag != 0) {
        saved_random_seed[0] = rng_state->randSeed;
        return;
    }
    rng_state->randSeed = saved_random_seed[0];
}

/* Set the dungeon random seed, g_game_work.randSeed, to a saved value. */
void restore_dungeon_random_seed(s32 saved_seed) {
    g_game_work.randSeed = saved_seed;
}

/* Return a 16-bit random value within the inclusive bounds. */
u16 random_dungeon_range_16(u32 bound_a, u32 bound_b) {
    u32 swap_or_roll;
    u32 upper;
    u32 lower;

    lower = bound_a;
    upper = bound_b;
    if (upper < lower) {
        swap_or_roll = upper;
        upper = lower;
        lower = swap_or_roll;
    }
    swap_or_roll = generate_random_value() & 0xFFFF;
    return swap_or_roll % (upper - lower + 1) + lower;
}

/* Count occupied floor item slots at these tile coordinates regardless of height. */
s16 count_floor_items_at_tile(s16 tile_x, s16 tile_y) {
    DungeonItemEntry *ground_item;
    DungeonItemPosition *item_position;
    s32 match_count;
    s32 entry_index;
    s32 match_x;
    s32 match_y;

    match_count = 0;
    entry_index = 0;
    match_x = tile_x;
    match_y = tile_y;
    item_position = dungeon_ground_item_positions;
    ground_item = dungeon_ground_items;
    do {
        if ((ground_item->kind != ITEM_KIND_NONE) && (item_position->x == match_x) &&
            (item_position->y == match_y)) {
            match_count += 1;
        }
        item_position++;
        entry_index += 1;
        ground_item += 1;
    } while (entry_index < GROUND_ITEM_COUNT);
    return match_count;
}
