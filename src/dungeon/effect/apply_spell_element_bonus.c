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
    DungeonItemEntry *type6_data;
    DungeonItemEntry *type7_data;
    DungeonItemEntry *type8_data;

    switch ((s16)(resolve_alternate_spell_id(effect_id) - 1)) {
    case 0:
    {
        s32 value_bonus =
            (s32) (actor->attack_power * current_spell_effect_variant) / (s32) (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_FIRE;
        actor->attack_power += value_bonus;
        return;
    }
    case 1:
    {
        s32 value_bonus =
            (s32) (actor->attack_power * current_spell_effect_variant) / (s32) (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_WATER;
        actor->attack_power += value_bonus;
        return;
    }
    case 2:
    {
        s32 value_bonus =
            (s32) (actor->attack_power * current_spell_effect_variant) / (s32) (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_WIND;
        actor->attack_power += value_bonus;
        return;
    }
    case 6:
        type6_data = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        if (type6_data->kind == ITEM_KIND_WAND) {
            if (type6_data->subtype == (ITEM_SCARLET_WAND)) {
                actor->attack_power = (s16) ((u16) actor->attack_power
                    + ((s32) (actor->attack_power * current_spell_effect_variant * 2) / (s32) (current_spell_effect_variant
                    + 1)));
                return;
            }
            actor->attack_power = (s16) ((u16) actor->attack_power + ((s32) (actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant + 1)));
            return;
        }
        bonus_base = actor->attack_power - ((s32) (get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == (5)) {
            actor->attack_power = (s16) ((u16) actor->attack_power + ((bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant
                + 1)));
        } else {
            actor->attack_power = (s16) ((u16) actor->attack_power
                + ((bonus_base * current_spell_effect_variant) / (s32) (current_spell_effect_variant
                + 1)));
        }
        return;
    case 7:
        type7_data = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        if (type7_data->kind == ITEM_KIND_WAND) {
            if (type7_data->subtype == (ITEM_STREAM_WAND)) {
                actor->attack_power = (s16) ((u16) actor->attack_power
                    + ((s32) (actor->attack_power * current_spell_effect_variant * 2) / (s32) (current_spell_effect_variant
                    + 1)));
                return;
            }
            actor->attack_power = (s16) ((u16) actor->attack_power + ((s32) (actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant + 1)));
            return;
        }
        bonus_base = actor->attack_power - ((s32) (get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == (6)) {
            actor->attack_power = (s16) ((u16) actor->attack_power + ((bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant
                + 1)));
        } else {
            actor->attack_power = (s16) ((u16) actor->attack_power
                + ((bonus_base * current_spell_effect_variant) / (s32) (current_spell_effect_variant
                + 1)));
        }
        return;
    case 8:
        type8_data = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_WIND;
        if (type8_data->kind == ITEM_KIND_WAND) {
            if (type8_data->subtype == (ITEM_GULF_WAND)) {
                actor->attack_power = (s16) ((u16) actor->attack_power
                    + ((s32) (actor->attack_power * current_spell_effect_variant * 2) / (s32) (current_spell_effect_variant
                    + 1)));
                return;
            }
            actor->attack_power = (s16) ((u16) actor->attack_power + ((s32) (actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant + 1)));
            return;
        }
        bonus_base = actor->attack_power - ((s32) (get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == (7)) {
            actor->attack_power = (s16) ((u16) actor->attack_power + ((bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant
                + 1)));
        } else {
            actor->attack_power = (s16) ((u16) actor->attack_power
                + ((bonus_base * current_spell_effect_variant) / (s32) (current_spell_effect_variant
                + 1)));
        }
        return;
    case 12:
    case 39:
    case 42:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case 13:
    case 40:
    case 43:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case 15:
    case 18:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case 16:
    case 19:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case 21:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case 22:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case 30:
    case 33:
    case 36:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case 31:
    case 34:
    case 37:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case 14:
    case 17:
    case 20:
    case 23:
    case 32:
    case 35:
    case 38:
    case 41:
    case 44:
        updated_flags = actor->flags14 | ACTOR_ELEMENT_WIND;
        actor->flags14 = updated_flags;
        return;
    case 48:
    default:
        return;
    }
}
