#ifndef TOWN_H
#define TOWN_H
struct TownPlayerRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct IntVector3;
struct SceneObjectSet;

#include "common.h"

/* Callback entry points. */
struct TownObjectRecord;
void fade_effect_and_mark_cleanup(struct TownObjectRecord *object, s32 unused, struct SpriteFrameState *sprite);

struct DungeonItemEntry *set_item_w0(s8 item_id, s8 item_kind, s8 amount, s8 flags);

#include "shared/town_object.h"
void start_player_short_standing(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *sprite);
void begin_town_attack_wind_up(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                               struct SpriteFrameState *sprite);
void start_player_pick_up_animation(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *sprite);
#include "town/player/action_object.h"

void begin_airborne_player_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                  struct SpriteFrameState *sprite);

void init_height_interpolation_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                      struct SpriteFrameState *sprite);

s32 forward_context_request_to_handler_b(struct SceneObjectSet *set, s32 entry_index);
s32 forward_context_request_to_handler_c(struct SceneObjectSet *set, s32 entry_index);
s32 forward_context_request_to_handler_d(struct SceneObjectSet *set, s32 entry_index);
s32 forward_context_request_to_handler_e(struct SceneObjectSet *set, s32 entry_index);
s32 forward_context_request_to_handler_f(struct SceneObjectSet *set, s32 entry_index);
s32 forward_context_request_to_handler_g(struct SceneObjectSet *set, s32 entry_index);
void set_scene_entry_flag_k(void);
void start_timed_player_walk_to_xy(s32 facing, s32 x, s32 y);
void turn_kewne_follower_back_by_quarters(TownObjectRecord *object);

#include "shared/item_menu.h"
struct StoragePage;
struct DungeonItemEntry;
struct MovingCollider;
void apply_bound_adjustments(struct MovingCollider *collider, ObjectPosition *position);
void populate_paged_entries_with_brightness(ItemMenuPart **entries, struct StoragePage *page_info,
                                            struct DungeonItemEntry **source_table);
#include "town/menu/digit_parts.h"
struct DungeonItemEntry;
void remove_selected_entry_from_list(struct DungeonItemEntry **list, s32 index);
struct StorageMenuObject;
void update_storage_menu_highlights(struct StorageMenuObject *menu);

#include "town/scene/grid_queries.h"
void retire_object_or_animate_sprite(TownObjectRecord *object, ObjectPosition *position,
                                     struct SpriteFrameState *sprite);
struct ItemMenuPart;
void remove_item_menu_entry_objects(struct ItemMenuPart **entries, s32 entryCount);
void set_ultima_egg_pickup_flag(TownObjectRecord *body, TownObjectRecord *unused_owner,
                                ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
s16 *town_map_mod_read_p(s16 world_x, s16 world_y);
struct TownObjectRecord;

struct TownFlaggedSceneEntryTable;
struct TownFlaggedSceneEntryTable *init_weapon_shop_goods(struct TownFlaggedSceneEntryTable *table);

s32 is_building_in_slot_first_byte(s32 building_id);

void update_actor_movement_with_radial_effects(struct TownPlayerRecord *player, ObjectPosition *position,
                                               struct SpriteFrameState *sprite);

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

void create_shrinking_white_fade_effect(struct ObjectPosition *position);

struct DungeonItemEntry;

/* start_player_short_standing at 0x800AAA58. */
void start_player_throw_slide(struct TownPlayerRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* retire_object_or_animate_sprite at 0x800A7B14. */
void finalize_checked_object_or_fallback(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* is_building_in_slot_first_byte at 0x8001E7E4. */
s32 record_value_table_contains_first_byte(s32);

#endif
