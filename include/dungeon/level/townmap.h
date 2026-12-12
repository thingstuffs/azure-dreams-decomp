#ifndef DUNGEON_TOWN_MAP_H
#define DUNGEON_TOWN_MAP_H

struct ObjectNodeHeader;
#include "common.h"
#include "town/map/building_grid_g00638.h"
#include "town/map/body.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "sdk/libgpu.h"
#include "slus/town_map_selection_data.h"
#include "town/map/state_ids_data.h"
#include "town/map/link_slots_data.h"
#include "town/scene/resource_request_data.h"
extern s32 town_resource_descriptors[218];
extern u8 town_resource_command[12];
#include "town/data.h"
extern void *find_free_pool_record(void);
extern void init_unit_scale_record(Rec_D_80081FDC *, s32);
extern void clear_word(s32 *value);
extern void unlink_active_node(ObjectNodeHeader *node);
extern void push_node_onto_free_list(struct ObjectNodeHeader *);
extern u8 town_map_status;
extern void *register_node(void *, void *);
extern void copy_window_params(void *, u32); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
struct Container;
struct Source;
extern void func_800375C0(struct Container *container, struct Source *source);
extern void unlink_node_if_registered(void *);
extern u8 town_map_tag;
extern u8 D_80037714;
extern u8 town_map_marker_sprite_source;
extern u32 D_800CFB74[];
extern u8 town_map_countdown_ticks[];
extern TownMapUpdate D_800CFC44[];

extern void *town_map_state_values[];
extern u8 town_map_cancel_script[];
extern u8 town_map_confirm_script[];
void process_pending_resource_load(void);
void write_resource_command(s32 value, s32 command);
void write_town_map_resource_command(s32 entry_index);
s32 town_map_set(u8 *entries, s32 entry_count);
s32 town_map_del(void);
s32 clear_town_map_status(void);
void initialize_town_map_object_state(s32 mode, s32 *list, ObjectNodeHeader *init_context, Rec_D_80081FDC *target_object);
void run_map_object_callback(TownMapBody *object, ObjectPosition *position, SpriteFrameState *sprite);
void advance_town_map_countdown_callback(TownMapBody *state, ObjectPosition *position, SpriteFrameState *sprite);
void lower_town_map_object_value_to_input(TownMapBody *state);
void lower_town_map_value_to_input(TownMapBody *state);
void raise_town_map_value_to_input(TownMapBody *actor);
void lower_town_map_value_and_resume_input(TownMapBody *object);
void handle_town_map_input(TownMapBody *object, ObjectPosition *view_params, SpriteFrameState *update_context);
void restore_town_map_input_state(TownMapBody *state);
#endif
