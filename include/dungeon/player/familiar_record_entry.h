#ifndef DUNGEON_PLAYER_FAMILIAR_RECORD_ENTRY_H
#define DUNGEON_PLAYER_FAMILIAR_RECORD_ENTRY_H

#include "common.h"
#include "game.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_status.h"

struct ActorRecord;
struct ObjectNodeHeader;

/* Recall saves the first 0x8C bytes of an actor, ending before the action
 * handler. Fusion copies into an equally sized preview. The slot table
 * can point at this common prefix of a live actor or at a saved entry.
 * The members are those of ActorRecord, which says what each one is. */
typedef struct FamiliarRecord {
    u8 attack;
    u8 defense;
    u8 agility;
    u8 luck;
    u8 level_max_mp;
    u8 level_max_hp;
    u16 exp_reward;
    ActorAbility abilities[3];
    u8 level;
    u8 ai_mode;
    u8 species;
    u32 flags14;
    s32 experience;
    u32 flags1C;
    s16 attack_power;
    s16 defense_power;
    u8 mp_fraction;
    u8 mp;
    u8 current_attack;
    u8 current_defense;
    u8 hp;
    u8 max_hp;
    s16 facing;
    ActorStatusSlot status[4];
    char name[13];
    s8 pending_experience_high;
    s8 pending_experience_low;
    u8 town_monster_slot;
    u8 unk_44;
    u8 approach_direction;
    u16 action_flags;
    DungeonItemEntry carried_item;
    DungeonItemEntry *weapon;
    struct DungeonItemEntry *shield;
    s32 status_flags;
    struct ObjectNodeHeader *previous_actor_header;
    struct ObjectNodeHeader *next_actor_header;
    struct ActorRecord *target;
    s16 hp_delta;
    u8 max_mp;
    u8 unk_67;
    u8 base_attack;
    u8 base_defense;
    s16 movement_facing;
    u8 turn_fraction;
    s8 pending_turn_updates;
    s16 turn_speed;
    u8 unk_70;
    u8 movement_queue_state;
    s8 target_tile_x;
    s8 target_tile_y;
    u8 path_x[8];
    u8 path_y[8];
    u8 accuracy;
    s8 attack_bonus;
    u8 defense_bonus;
    u8 unk_87;
    s16 ground_height;
    s16 action_param;
} FamiliarRecord;

#endif
