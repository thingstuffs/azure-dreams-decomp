#include "common.h"
#include "engine/entity.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"
#include "shared/item_ids.h"
#include "shared/actor_status_flags.h"

/* Copy stats, abilities, statuses and name. Copy the carried item if the destination slot is empty
 * or the source item has kind ITEM_KIND_SWORD. Both tests can copy the item. Recalculate effects last. */
void copy_entity_record(ActorRecord *dst_record, FamiliarRecord *src_record) {
    s32 index;
    dst_record->creature.attack = src_record->attack;
    dst_record->creature.defense = src_record->defense;
    dst_record->creature.agility = src_record->agility;
    dst_record->creature.luck = src_record->luck;
    dst_record->creature.level_max_mp = src_record->level_max_mp;
    dst_record->creature.level_max_hp = src_record->level_max_hp;
    dst_record->creature.exp_reward = src_record->exp_reward;
    for (index = ACTOR_LAST_ABILITY_SLOT; index >= 0; index--) {
        dst_record->creature.abilities[index].id = src_record->abilities[index].id;
        dst_record->creature.abilities[index].stored_level = src_record->abilities[index].stored_level;
    }
    dst_record->creature.level = src_record->level;
    dst_record->creature.ai_mode = src_record->ai_mode;
    dst_record->creature.species = src_record->species;
    dst_record->creature.property_flags =
        (dst_record->creature.property_flags | src_record->property_flags) & ~ACTOR_MOTION_HELD;
    dst_record->creature.experience = src_record->experience;
    dst_record->creature.state_flags = (dst_record->creature.state_flags | src_record->state_flags) &
                                       ~(ACTOR_PUSH_PENDING | ACTOR_UNAVAILABLE | ACTOR_LIFTED | ACTOR_NO_STATUS_TINT);
    dst_record->creature.attack_power = src_record->attack_power;
    dst_record->creature.defense_power = src_record->defense_power;
    /* The fraction and whole points of the current MP are copied as one halfword. */
    __builtin_memcpy(&dst_record->creature.mp_fraction, &src_record->mp_fraction, 2);
    dst_record->creature.current_attack = src_record->current_attack;
    dst_record->creature.current_defense = src_record->current_defense;
    dst_record->creature.hp = src_record->hp;
    dst_record->creature.facing = src_record->facing;
    for (index = ACTOR_LAST_STATUS_SLOT; index >= 0; index--) {
        dst_record->creature.status[index] = src_record->status[index];
    }
    for (index = 12; index >= 0; index--) {
        dst_record->creature.name[index] = src_record->name[index];
    }
    dst_record->creature.town_monster_slot = src_record->town_monster_slot;
    dst_record->creature.taken_from_hut = src_record->taken_from_hut;
    if (dst_record->creature.carried_item.kind == ITEM_KIND_NONE) {
        __builtin_memcpy(&dst_record->creature.carried_item, &src_record->carried_item, sizeof(DungeonItemEntry));
    }
    if (src_record->carried_item.kind == ITEM_KIND_SWORD) {
        __builtin_memcpy(&dst_record->creature.carried_item, &src_record->carried_item, sizeof(DungeonItemEntry));
        if (src_record->weapon != NULL) {
            dst_record->creature.weapon = &dst_record->creature.carried_item;
        }
    }
    dst_record->creature.approach_direction = src_record->approach_direction;
    dst_record->creature.talent_flags = src_record->talent_flags;
    apply_entity_effects(&dst_record->creature);
}
