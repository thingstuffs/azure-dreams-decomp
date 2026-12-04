#include "shared/item_ids.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "dungeon/effect.h"
#include "dungeon/player.h"



/* cfail-repair: tf7-phase1-cache-v3 */
s32 resolve_alternate_spell_id(); /* Unprototyped: retail call extends the result to this declared width; no shared prototype keeps it */                             /* extern */

/* Apply effect flags and value bonuses based on the effect and attached record data. */
void apply_spell_element_bonus(s16 effect_id, ActorRecord *unused_arg, ActorRecord *record) {
    s32 effect_offset;
    s32 effect_index;
    s16 unused_value;
    s32 bonus_base;
    s32 updated_flags;
    DungeonItemEntry *type6_data;
    DungeonItemEntry *type7_data;
    DungeonItemEntry *type8_data;

    effect_offset = resolve_alternate_spell_id(effect_id) - 1;
    effect_index = (s16) effect_offset;
    switch (effect_index) {
    case 0:
    {
        s32 value_bonus =
            (s32) (record->attack_power * current_spell_effect_variant) / (s32) (current_spell_effect_variant
            + 1);
        s32 flags = record->flags14 | ACTOR_ELEMENT_FIRE;
        record->flags14 = flags;
        record->attack_power = record->attack_power + value_bonus;
        return;
    }
    case 1:
    {
        s32 value_bonus =
            (s32) (record->attack_power * current_spell_effect_variant) / (s32) (current_spell_effect_variant
            + 1);
        s32 flags = record->flags14 | ACTOR_ELEMENT_WATER;
        record->flags14 = flags;
        record->attack_power = record->attack_power + value_bonus;
        return;
    }
    case 2:
    {
        s32 value_bonus =
            (s32) (record->attack_power * current_spell_effect_variant) / (s32) (current_spell_effect_variant
            + 1);
        s32 flags = record->flags14 | ACTOR_ELEMENT_WIND;
        record->flags14 = flags;
        record->attack_power = record->attack_power + value_bonus;
        return;
    }
    case 6:
        type6_data = record->weapon;
        record->flags14 = (s32) (record->flags14 | (ACTOR_ELEMENT_FIRE));
        if (type6_data->kind == ITEM_KIND_WAND) {
            if (type6_data->subtype == (ITEM_SCARLET_WAND)) {
                record->attack_power = (s16) ((u16) record->attack_power
                    + ((s32) (record->attack_power * current_spell_effect_variant * 2) / (s32) (current_spell_effect_variant
                    + 1)));
                return;
            }
            record->attack_power = (s16) ((u16) record->attack_power + ((s32) (record->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant + 1)));
            return;
        }
        bonus_base = record->attack_power - ((s32) (get_clamped_adjusted_value(record) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        {
            DungeonItemEntry *weapon = record->weapon;
            if (weapon->subtype == (5)) {
                record->attack_power = (s16) ((u16) record->attack_power + ((bonus_base * (current_spell_effect_variant
                    + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant
                    + 1)));
            } else {
                record->attack_power = (s16) ((u16) record->attack_power
                    + ((bonus_base * current_spell_effect_variant) / (s32) (current_spell_effect_variant
                    + 1)));
            }
        }
        return;
    case 7:
        type7_data = record->weapon;
        record->flags14 = (s32) (record->flags14 | (ACTOR_ELEMENT_WATER));
        if (type7_data->kind == ITEM_KIND_WAND) {
            if (type7_data->subtype == (ITEM_STREAM_WAND)) {
                record->attack_power = (s16) ((u16) record->attack_power
                    + ((s32) (record->attack_power * current_spell_effect_variant * 2) / (s32) (current_spell_effect_variant
                    + 1)));
                return;
            }
            record->attack_power = (s16) ((u16) record->attack_power + ((s32) (record->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant + 1)));
            return;
        }
        bonus_base = record->attack_power - ((s32) (get_clamped_adjusted_value(record) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        {
            DungeonItemEntry *weapon = record->weapon;
            if (weapon->subtype == (6)) {
                record->attack_power = (s16) ((u16) record->attack_power + ((bonus_base * (current_spell_effect_variant
                    + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant
                    + 1)));
            } else {
                record->attack_power = (s16) ((u16) record->attack_power
                    + ((bonus_base * current_spell_effect_variant) / (s32) (current_spell_effect_variant
                    + 1)));
            }
        }
        return;
    case 8:
        type8_data = record->weapon;
        record->flags14 = (s32) (record->flags14 | (ACTOR_ELEMENT_WIND));
        if (type8_data->kind == ITEM_KIND_WAND) {
            if (type8_data->subtype == (ITEM_GULF_WAND)) {
                record->attack_power = (s16) ((u16) record->attack_power
                    + ((s32) (record->attack_power * current_spell_effect_variant * 2) / (s32) (current_spell_effect_variant
                    + 1)));
                return;
            }
            record->attack_power = (s16) ((u16) record->attack_power + ((s32) (record->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant + 1)));
            return;
        }
        bonus_base = record->attack_power - ((s32) (get_clamped_adjusted_value(record) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        {
            DungeonItemEntry *weapon = record->weapon;
            if (weapon->subtype == (7)) {
                record->attack_power = (s16) ((u16) record->attack_power + ((bonus_base * (current_spell_effect_variant
                    + (current_spell_effect_variant >> 1))) / (s32) (current_spell_effect_variant
                    + 1)));
            } else {
                record->attack_power = (s16) ((u16) record->attack_power
                    + ((bonus_base * current_spell_effect_variant) / (s32) (current_spell_effect_variant
                    + 1)));
            }
        }
        return;
    case 12:
    case 39:
    case 42:
        record->flags14 = record->flags14 | ACTOR_ELEMENT_FIRE;
        return;
    case 13:
    case 40:
    case 43:
        record->flags14 = record->flags14 | ACTOR_ELEMENT_WATER;
        return;
    case 15:
    case 18:
        record->flags14 = record->flags14 | ACTOR_ELEMENT_FIRE;
        return;
    case 16:
    case 19:
        record->flags14 = record->flags14 | ACTOR_ELEMENT_WATER;
        return;
    case 21:
        record->flags14 = record->flags14 | ACTOR_ELEMENT_FIRE;
        return;
    case 22:
        record->flags14 = record->flags14 | ACTOR_ELEMENT_WATER;
        return;
    case 30:
    case 33:
    case 36:
        record->flags14 = record->flags14 | ACTOR_ELEMENT_FIRE;
        return;
    case 31:
    case 34:
    case 37:
        record->flags14 = record->flags14 | ACTOR_ELEMENT_WATER;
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
        updated_flags = record->flags14 | ACTOR_ELEMENT_WIND;
        record->flags14 = updated_flags;
        return;
    case 48:
    default:
        return;
    }
}
