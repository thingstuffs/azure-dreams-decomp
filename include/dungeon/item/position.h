#ifndef DUNGEON_ITEM_POSITION_H
#define DUNGEON_ITEM_POSITION_H
/* Prototypes of the functions defined in src/dungeon/item/position/. */

struct SpriteFrameState;
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"

/* apply_holy_beam_tile_item.c */
s32 apply_holy_beam_tile_item(ActorRecord *body, DungeonItemEntry *object_data, s16 action_type);

/* apply_malicious_light_tile_item.c */
s32 apply_malicious_light_tile_item(struct ActorRecord *actor, DungeonItemEntry *item, s16 action);

/* create_and_initialize_player_tile_actor.c */
s32 create_and_initialize_player_tile_actor(void);

/* find_neighbor_outside_room.c */
s32 find_neighbor_outside_room(struct SpriteFrameState *sprite, s16 *direction);

/* find_neighbor_inside_room.c */
s32 find_neighbor_inside_room(struct SpriteFrameState *sprite, s16 *direction_out);

/* forward_monster_coordinate_delta.c */
s32 calculate_planar_heading(s16 start_x, s16 start_y, s16 end_x, s16 end_y);

/* get_rounded_facing_and_rounding_flag.c */
s32 get_rounded_facing_and_rounding_flag(s16 start_x, s16 start_y, s16 end_x, s16 end_y, u16 *flags);

/* is_map_coordinate_out_of_bounds.c */
s32 is_map_coordinate_out_of_bounds(s16 x, s16 y);

extern u8 holy_beam_after_item_name_text[];
extern u8 holy_beam_follow_up_message[];
extern u8 holy_beam_period[];
#endif
