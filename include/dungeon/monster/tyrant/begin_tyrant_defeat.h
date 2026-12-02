#include "shared/entity.h"
#ifndef DUNGEON_OVL_7F0F7800_P07_H
#define DUNGEON_OVL_7F0F7800_P07_H
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"


extern void select_sprite_entry(void *object, s16 table_index, s16 entry_index);
extern void func_80047784(SpriteFrameState *object, s16 table_index, s16 entry_index);
extern void * get_unused_text_buffer(void);
extern u8 * expand_text_control_codes();
extern void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
#include "dungeon/player/object/action_state.h"
#include "shared/sprite_frame_state.h"
extern u8 tyrant_defeat_suffix_text[];
extern u8 tyrant_frame_set_1[];
void begin_tyrant_defeat(ActorRecord *work_in, ObjectPosition *part_a, SpriteFrameState *part_b_in, ActorRecord *actor);
#endif
