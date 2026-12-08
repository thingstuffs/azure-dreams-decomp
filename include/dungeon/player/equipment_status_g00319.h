#ifndef DUNGEON_PLAYER_EQUIPMENT_STATUS_G00319_H
#define DUNGEON_PLAYER_EQUIPMENT_STATUS_G00319_H
/* Equipment status shared declarations. */

#include "common.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "m2c_compat.h"

extern u8 equip_bag_full_lead_text[];
extern u8 equip_bag_full_suffix_text[];
/* Retail sets a3 to 10 at 0x80099114 before reading it; no incoming argument. */
extern void *get_unused_text_buffer(void);
#include "dungeon/system.h"
#include "engine/graphics.h"
#include "slus.h"
extern u8 item_suffix_strings_crystal_bell_loupe[];
extern u8 weapon_attack_bonus_table[];
extern u8 weapon_accuracy_table[];
extern u8 wand_attack_bonus_table[];
extern u8 wand_accuracy_table[];
extern u8 weapon_cannot_equip_mid_text[];
extern u8 weapon_cursed_remove_blocked_suffix_text[];
extern u8 weapon_equipped_suffix_text[];
extern u8 weapon_cursed_equip_suffix_text[];
extern u8 weapon_unequipped_suffix_text[];
extern u8 shield_defense_bonus_table[];
extern u8 shield_cursed_remove_blocked_suffix_text[];
extern u8 shield_equipped_suffix_text[];
extern u8 shield_cursed_equip_suffix_text[];
extern u8 shield_unequipped_suffix_text[];

struct DungeonItemEntry;
#include "dungeon/item/message/text.h"
#include "dungeon/player.h"

#endif
