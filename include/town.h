#ifndef TOWN_H
#define TOWN_H
struct TownPlayerRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct IntVector3;
struct TownObjectSet;

#include "common.h"


/* func_806D6800.c */

/* Callback entry points. */
struct TownObjectRecord;
void fade_effect_and_mark_cleanup(struct TownObjectRecord *record, s32 unused, struct SpriteFrameState *effect);

/* Functions and data declared for other files. */
void *set_item_w0(s8 item_byte_0, s8 item_byte_1, s8 item_byte_2, s8 item_byte_3);

#include "shared/town_object.h"
void init_flagged_entity_action(struct TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *handler_context);
void init_threshold_countdown_action(struct TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *sprite);
void init_timed_dispatch_action(struct TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_action_object(struct TownPlayerRecord *record, struct ObjectPosition *ptr, struct SpriteFrameState *sprite);
void initialize_action_object_with_counter(struct TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *sprite);
s32 input_angle_with_offset(s32 unused, s32 angle_offset);

void init_sound_threshold_action(struct TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *sprite);


void init_height_interpolation_action(struct TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *sprite);

s32 forward_context_request_to_handler_b(struct TownObjectSet *entry, s32 entry_index);
s32 forward_context_request_to_handler_c(struct TownObjectSet *entry, s32 entry_index);
s32 forward_context_request_to_handler_d(struct TownObjectSet *entry, s32 entry_index);
s32 forward_context_request_to_handler_e(struct TownObjectSet *entry, s32 entry_index);
s32 forward_context_request_to_handler_f(struct TownObjectSet *entry, s32 entry_index);
s32 forward_context_request_to_handler_g(struct TownObjectSet *entry, s32 entry_index);
void set_scene_entry_flag_k(void);
void initialize_entity_handlers_and_position(s32 entity_id, s32 x, s32 y);
void update_timed_state_transition(TownObjectRecord *state);

#include "shared/item_menu.h"
struct StoragePage;
struct DungeonItemEntry;
struct MovingCollider;
void apply_bound_adjustments(struct MovingCollider *collider, ObjectPosition *position);
void populate_paged_entries_with_brightness(ItemMenuPart **entries, struct StoragePage *page_info, struct DungeonItemEntry **source_table);
#include "town/menu/digit_parts.h"
struct DungeonItemEntry;
void remove_selected_entry_from_list(struct DungeonItemEntry **list, s32 index);
struct StorageMenuObject;
void update_entry_resources_and_brightness(struct StorageMenuObject *menu);

void start_adjustment_at_value_bounds(struct MovingCollider *collider, ObjectPosition *position);
void clear_indexed_table_flag(struct DungeonItemEntry *record);
s32 directional_buttons_to_angle(s32 buttons);
struct ItemMenuInput;
void dispatch_item_menu_request_result(struct ItemMenuInput *request);
#include "town/scene/grid_queries.h"
s32 load_actor_display_resource(ItemMenuObject *object, s32 entry_count);
void retire_object_or_animate_sprite(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);
struct ItemMenuTransition;
s32 load_item_menu_display_resource(struct ItemMenuTransition *object, s32 resource_id);
s16 *map_cell_address_at_tile(s32 tile_x, s32 tile_y);
struct ItemMenuPart;
void remove_item_menu_entry_objects(struct ItemMenuPart **entries, s32 entryCount);
void set_paired_entry_brightness(struct StorageMenuObject *menu);
void set_ultima_egg_pickup_flag(u16 *record);
struct ItemMenuInputObject;
void sort_selected_record_entries(struct ItemMenuInputObject *record);
s16 *town_map_mod_read_p(s16 world_x, s16 world_y);
struct TownObjectRecord;
void remove_object_with_item_data(struct TownObjectRecord *object, s32 item_index);

struct TownFlaggedSceneEntryTable;
struct TownFlaggedSceneEntryTable *init_scene_entry_table_defaults(struct TownFlaggedSceneEntryTable *table);

s32 town_pair_table_has_first(s32 target_value);

void update_actor_movement_with_radial_effects(struct TownPlayerRecord *object_id, ObjectPosition *object, struct SpriteFrameState *sprite);

extern s32 scene_entry_d_value;
extern s32 race_course_rescan_requested;
extern s32 scene_entry_a_value;
extern u8 scene_entry_a_buffer[];
extern u8 scene_entry_b_buffer[];
extern u8 *height_interpolation_direction_frames[2];
extern u8 *sixty_tick_target_action_direction_frames[];
extern u8 *short_record_action_direction_frames[2];
extern u8 *extended_record_action_direction_frames[2];
extern s16 devkit_slot_reset_flag_id[];

void create_shrinking_white_fade_effect(struct IntVector3 *position);

struct DungeonItemEntry;
struct SpritePartTexture;
void *format_item_value_and_flag_marker(struct SpritePartTexture *output, struct DungeonItemEntry *item);

/* init_flagged_entity_action at 0x800AAA58. */
void initialize_record_with_pointer_and_code(struct TownPlayerRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* retire_object_or_animate_sprite at 0x800A7B14. */
void finalize_checked_object_or_fallback(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* town_pair_table_has_first at 0x8001E7E4. */
s32 record_value_table_contains_first_byte(s32);

#endif
