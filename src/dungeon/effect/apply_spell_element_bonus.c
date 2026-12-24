#include "shared/item_ids.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "dungeon/effect.h"
#include "dungeon/player.h"

#include "dungeon/actor.h"

/* Apply effect flags and value bonuses based on the effect and attached record data. */
void apply_spell_element_bonus(s16 effect_id, ActorRecord *unused_target, ActorRecord *actor) {
    s32 bonus_base;
    s32 updated_flags;
    DungeonItemEntry *fire_weapon;
    DungeonItemEntry *water_weapon;
    DungeonItemEntry *wind_weapon;

    switch ((s16)resolve_alternate_spell_id(effect_id)) {
    case 1:
    {
        s32 value_bonus =
            actor->attack_power * current_spell_effect_variant / (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_FIRE;
        actor->attack_power += value_bonus;
        return;
    }
    case 2:
    {
        s32 value_bonus =
            actor->attack_power * current_spell_effect_variant / (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_WATER;
        actor->attack_power += value_bonus;
        return;
    }
    case 3:
    {
        s32 value_bonus =
            actor->attack_power * current_spell_effect_variant / (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_WIND;
        actor->attack_power += value_bonus;
        return;
    }
    case 7:
        fire_weapon = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        if (fire_weapon->kind == ITEM_KIND_WAND) {
            if (fire_weapon->subtype == (ITEM_SCARLET_WAND)) {
                actor->attack_power += actor->attack_power * current_spell_effect_variant * 2 /
                    (current_spell_effect_variant + 1);
                return;
            }
            actor->attack_power += actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1)) / (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->attack_power - ((get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == (5)) {
            actor->attack_power += (bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (current_spell_effect_variant
                + 1);
        } else {
            actor->attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case 8:
        water_weapon = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        if (water_weapon->kind == ITEM_KIND_WAND) {
            if (water_weapon->subtype == (ITEM_STREAM_WAND)) {
                actor->attack_power += actor->attack_power * current_spell_effect_variant * 2 /
                    (current_spell_effect_variant + 1);
                return;
            }
            actor->attack_power += actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1)) / (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->attack_power - ((get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == (6)) {
            actor->attack_power += (bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (current_spell_effect_variant
                + 1);
        } else {
            actor->attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case 9:
        wind_weapon = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_WIND;
        if (wind_weapon->kind == ITEM_KIND_WAND) {
            if (wind_weapon->subtype == (ITEM_GULF_WAND)) {
                actor->attack_power += actor->attack_power * current_spell_effect_variant * 2 /
                    (current_spell_effect_variant + 1);
                return;
            }
            actor->attack_power += actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1)) / (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->attack_power - ((get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == (7)) {
            actor->attack_power += (bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (current_spell_effect_variant
                + 1);
        } else {
            actor->attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case 13:
    case 40:
    case 43:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case 14:
    case 41:
    case 44:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case 16:
    case 19:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case 17:
    case 20:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case 22:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case 23:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case 31:
    case 34:
    case 37:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case 32:
    case 35:
    case 38:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case 15:
    case 18:
    case 21:
    case 24:
    case 33:
    case 36:
    case 39:
    case 42:
    case 45:
        updated_flags = actor->flags14 | ACTOR_ELEMENT_WIND;
        actor->flags14 = updated_flags;
        return;
    case 49:
    default:
        return;
    }
}
