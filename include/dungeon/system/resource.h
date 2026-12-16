#ifndef DUNGEON_OVL_D54C_H
#define DUNGEON_OVL_D54C_H
#include "common.h"
#include "shared/resident_resources.h"
#include "sdk/memory.h"
#include "engine/resource.h"
#include "m2c_compat.h"
#include "shared/resource_descriptor_table_data.h"
#include "engine/scene/command_words.h"
extern s32 func_8008AC84(s32);
void copy_words_backward_from_offset(u8 *dest_addr, u8 *src_addr, s32 byte_count);
s32 sum_resource_bytes(s32 entry_count);
s32 find_resource_index_by_key(s32 first_byte, s32 second_byte, s32 halfword_value);
void shift_resource_entries_and_data(s32 record_count, s32 data_offset);
void move_resource_to_front(s32 entry_index);
u32 *find_packed_resource_descriptor(s32 key_flag, s32 key_high, s32 key_low);
s32 install_resource_descriptor_at_front(s32 resource_kind, s32 resource_group, s32 resource_id, s32 entry_index);
void ensure_resource_at_front(s32 resource_flag, s32 resource_group, s32 resource_id);
void submit_object_resource_data(ScriptedSceneObject *object);
#endif
