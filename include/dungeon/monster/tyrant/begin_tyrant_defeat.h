#include "shared/entity.h"
#ifndef DUNGEON_OVL_7F0F7800_P07_H
#define DUNGEON_OVL_7F0F7800_P07_H
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"


#include "dungeon/item/message/buffer.h"
extern void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
#include "dungeon/player/object/action_state.h"
#include "shared/sprite_frame_state.h"
extern u8 tyrant_go_wild_suffix_text[];
#include "dungeon/data.h"
void begin_tyrant_go_wild(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
#endif
