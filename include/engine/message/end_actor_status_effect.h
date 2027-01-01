#ifndef ENGINE_MESSAGE_END_ACTOR_STATUS_EFFECT_H
#define ENGINE_MESSAGE_END_ACTOR_STATUS_EFFECT_H
#include "dungeon/effect/shade.h"
#include "dungeon/item.h"
#include "dungeon/actor/state.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

struct ObjectNodeHeader;
#include "common.h"
#include "shared/entity.h"
#include "dungeon/item/actor_target.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/familiar_record.h"

extern u8 status_end_sleep_text[];
extern u8 status_end_confusion_text[];
extern u8 status_end_blindness_text[];
extern u8 status_end_paralysis_text[];
extern u8 status_end_poison_text[];
extern u8 status_end_magic_bind_text[];
extern u8 status_end_speed_text[];
extern u8 status_end_anger_text[];
extern u8 status_end_frog_text[];
extern u8 status_end_brainwash_text[];
extern u8 status_end_no_mp_drain_text[];
extern u8 status_end_mirror_text[];
extern u8 status_end_fire_protect_text[];
extern u8 status_end_water_protect_text[];
extern u8 status_end_wind_protect_text[];

#include "dungeon/item/message/buffer.h"
#include "dungeon/item/message/text.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level/unlink_entity_node_api.h"

#endif
