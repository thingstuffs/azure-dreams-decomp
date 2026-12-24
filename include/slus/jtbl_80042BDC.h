#ifndef SLUS_JTBL_80042BDC_H
#define SLUS_JTBL_80042BDC_H
#include "dungeon/effect/shade.h"
#include "dungeon/actor/state.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"


struct ObjectNodeHeader;
#include "common.h"
#include "shared/entity.h"
#include "dungeon/item/actor_target.h"
#include "shared/record_ptrs.h"
extern int D_800814A0;
#include "shared/dungeon_status.h"




#include "dungeon/player/familiar_record.h"

extern u8 status_end_action_1_text[];
extern u8 status_end_action_2_text[];
extern u8 status_end_action_3_text[];
extern u8 status_end_action_4_text[];
extern u8 status_end_action_5_text[];
extern u8 status_end_action_6_text[];
extern u8 status_end_action_7_text[];
extern u8 status_end_action_9_text[];
extern u8 status_end_action_10_text[];
extern u8 status_end_action_12_text[];
extern u8 status_end_action_32_text[];
extern u8 status_end_action_21_to_23_text[];
extern u8 status_end_action_18_text[];
extern u8 status_end_action_19_text[];
extern u8 status_end_action_20_text[];

#include "dungeon/item/message/buffer.h"
#include "dungeon/item/message/text.h"
extern struct MonsterResourceSlot *find_or_retain_sprite_resource_slot(s32 requested_id, s32 requested_type);
#include "dungeon/actor/motion.h"
#include "dungeon/level/unlink_entity_node_api.h"

/* Dispatch entity actions, update flags, and create a replacement entity when requested. */


#endif
