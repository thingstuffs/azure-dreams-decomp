#ifndef DUNGEON_ACTOR_ABILITY_ELIGIBILITY_H
#define DUNGEON_ACTOR_ABILITY_ELIGIBILITY_H
/* Select eligible actor abilities and entries, check tile clearance, and advance status timers. */

#include "dungeon/level/tile_flags.h"
#include "common.h"
#include "dungeon/level.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "shared/def_table.h"
#include "shared/dungeon_moving_views.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_item_entries.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_height_query.h"

DungeonItemEntry *get_selected_item_data(void);


typedef struct {
    u8 pad0[0x11];
    u8 kind;
    u8 pad12[2];
} DungeonEntry;



#include "engine/item.h"
#include "sdk/abs.h"
#include "dungeon/item/position.h"
extern s32 generate_random_value(void);
extern s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
#include "dungeon/item/find_active_rect_containing_point_api.h"
/* This data symbol has no shared-catalog address. */

/* Unified external declarations, checked against their definitions and callers. */
extern s32 get_tile_chebyshev_distance(void *start_sprite, void *end_sprite);
#include "engine/message.h"

/* Functions defined in this file. */
s32 get_element_advantage(s32 left_mask, s32 right_mask);
s32 get_spell_range(s16 entry_index);


s32 has_empty_status_slot(ActorRecord *actor);


#endif
