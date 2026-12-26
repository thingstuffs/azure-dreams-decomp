#include "common.h"
#include "engine/entity.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"
#include "shared/item_ids.h"
#include "shared/actor_status_flags.h"


/* Copy record fields, merge flags, update the tagged group, and refresh the destination. */
void copy_entity_record(ActorRecord *dst_record, ActorRecord *src_record)
{
    s32 index;
    dst_record->attack = src_record->attack;
    dst_record->defense = src_record->defense;
    dst_record->agility = src_record->agility;
    dst_record->luck = src_record->luck;
    dst_record->level_max_mp = src_record->level_max_mp;
    dst_record->level_max_hp = src_record->level_max_hp;
    dst_record->exp_reward = src_record->exp_reward;
    for (index = 2; index >= 0; index--) {
        dst_record->abilities[index].id = src_record->abilities[index].id;
        dst_record->abilities[index].stored_level = src_record->abilities[index].stored_level;
    }
    dst_record->level = src_record->level;
    dst_record->ai_mode = src_record->ai_mode;
    dst_record->species = src_record->species;
    dst_record->flags14 = (dst_record->flags14 | src_record->flags14) & ~ACTOR_MOTION_HELD;
    dst_record->experience = src_record->experience;
    dst_record->flags1C = (dst_record->flags1C | src_record->flags1C) & ~(ACTOR_PUSH_PENDING | ACTOR_UNAVAILABLE | ACTOR_LIFTED | ACTOR_NO_STATUS_TINT);
    dst_record->attack_power = src_record->attack_power;
    dst_record->defense_power = src_record->defense_power;
    /* The fraction and whole points of the current MP are copied as one halfword. */
    __builtin_memcpy(&dst_record->mp_fraction, &src_record->mp_fraction, 2);
    dst_record->current_attack = src_record->current_attack;
    dst_record->current_defense = src_record->current_defense;
    dst_record->hp = src_record->hp;
    dst_record->facing = src_record->facing;
    for (index = 3; index >= 0; index--) {
        dst_record->status[index] = src_record->status[index];
    }
    for (index = 12; index >= 0; index--) {
        dst_record->name[index] = src_record->name[index];
    }
    dst_record->town_monster_slot = src_record->town_monster_slot;
    dst_record->taken_from_hut = src_record->taken_from_hut;
    if (dst_record->carried_item.kind == 0) {
        __builtin_memcpy(&dst_record->carried_item, &src_record->carried_item, sizeof(DungeonItemEntry));
    }
    if (src_record->carried_item.kind == ITEM_KIND_SWORD) {
        __builtin_memcpy(&dst_record->carried_item, &src_record->carried_item, sizeof(DungeonItemEntry));
        if (src_record->weapon != 0) {
            dst_record->weapon = &dst_record->carried_item;
        }
    }
    dst_record->approach_direction = src_record->approach_direction;
    dst_record->status_flags = src_record->status_flags;
    apply_entity_effects(dst_record);
}
