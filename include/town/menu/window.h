#ifndef MODULES_TOWN_TOWN_WINDOWS_H
#define MODULES_TOWN_TOWN_WINDOWS_H
#include "sdk/libc.h"
#include "slus/town_map_selection_data.h"
#include "sdk/libgte.h"
#include "town/shop/item_lookup.h"
#include "town/person/position.h"
#include "town/map/building_grid.h"
#include "engine/node/registration.h"
#include "engine/node/allocation.h"

struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

#include "town/map/variant_data.h"
#include "town/menu.h"
#include "shared/vector.h"

#include "town/scene/resource.h"
#include "shared/town_pointees.h"
#include "shared/town_services.h"
#include "shared/town_scene_image.h"
#include "dungeon/system.h"

typedef struct TownScriptBuffer {
    TownResourceContext *state;
    u8 script_text[1];
} TownScriptBuffer;

/* The corner builder adds the two unsigned offsets before applying width and height. */
typedef struct TownWindowRectangle {
    u16 x;
    u16 y;
    u16 offset_x;
    u16 offset_y;
    u16 width;
    u16 height;
} TownWindowRectangle;

/* The loaded town scene image: its first word receives the root pointer, its script text follows. */
#define LOADED_SCENE_IMAGE ((TownScriptBuffer *)LOADED_IMAGE_BASE)

void update_town_spawns_and_camera(void);
void reset_town_spawn_lists(void);
void spawn_town_objects_in_view_rectangles(void);
s32 spawn_town_entry_object(TownSpawnCallback callback, s32 angle_index, s32 state_index, u8 item_slot, u8 variant,
                            u8 height_mode, s32 creation_argument, s16 coord_x, s16 coord_y, TownSpawnEntry *entry);
void init_town_resource_context(TownRectangle **entries);
void clear_script_entry_statuses(TownRectangle **entries);
void clear_spawn_entry_active_flags(TownSpawnEntry *records);
void compute_four_point_coordinate_bounds(u16 *points, SignedPair16 *max_point, SignedPair16 *min_point);
void collect_overlapping_rectangles(SignedPair16 *query_max, SignedPair16 *query_min, TownRectangle **entries,
                                    TownRectangle **matches);
void rectangle_to_four_corners(TownWindowRectangle *rectangle, SignedPair16 *vertices);
void spawn_eligible_town_objects(TownSpawnEntry *entries, const u16 *bounds, s32 origin_x, s32 origin_y);
void retire_or_run_record_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void invoke_entity_callback_and_follow_up(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void update_item_or_suspend_offscreen_collider(TownObjectRecord *object, ObjectPosition *position,
                                               SpriteFrameState *sprite);
void install_state_dispatch_callback(TownObjectRecord *object, ObjectPosition *position);
s32 store_target_item_amount_subtype_word_and_name(void);
s32 open_monster_status_window(void);
s32 close_monster_status_window(void);
s32 open_target_monster_item_view(void);
s32 get_current_high_bit_flag(void);
s32 kewn_namewin_open(void);
s32 kewn_namewin_close_check(void);
s32 t_soukowin_open(void);
s32 t_soukowin_close_check(void);
void init_town_object_by_mode(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void update_object_pulse_brightness(TownObjectRecord *object, ObjectPosition *position,
                                    struct SpriteFrameState *sprite);
void init_pulsing_item_entity(TownObjectRecord *entity, ObjectPosition *position, struct SpriteFrameState *sprite);

#include "town/map.h"
#include "engine/object.h"

#include "town/player/state.h"
struct MovingCollider;
#include "town/event/object.h"
struct ActorRecord;
struct TownSlotSnapshot; /* TownSlotSnapshot (shared/game_state.h) */
#include "engine/scene.h"
struct ObjectNodeHeader;
#include "engine/item.h"
#include "town/menu/storage/item_transfer_menu.h"

extern TownRectangle **town_script_slot_cursor;
extern s32 entry_builder_controller_buffer;
extern TownRectangle *town_overlap_slots[];
typedef void (*TownObjectCallback)(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
extern TownObjectCallback town_object_callbacks[172];
/* The building records, then the map variants; reached through the scene root as banks. */
extern TownBuildingRecord *town_scene_bucket_banks[2];
extern TownServiceTable town_scene_service_callbacks;
extern TownResourceLinks town_resource_links;
extern void *town_familiar_sprite_entries[];
extern s16 shared_animation_sprite_table_index;
struct CollisionBounds;
extern struct CollisionBounds item_object_bounds;
extern struct CollisionBounds tall_item_object_bounds;
extern TownStateHandler item_object_state_handlers[];
extern TownStateHandler alternate_item_object_state_handlers[];
extern TownObjectRecord *town_target_record;
extern s32 item_subtype_script_words[];
#include "town/data.h"
extern ObjectNodeHeader *monster_status_window;
/* Each window opener stores the node it allocates in its handle and returns 0. Closing sets the node's removal flag. */
extern ObjectNodeHeader *active_item_view;
extern ObjectNodeHeader *storage_window_handle;

void init_fur_sweeping_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_vivian_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void select_object_state_by_mode_2(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

void init_cherrl_with_chappie_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_cherrl_nurse_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_selfi_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_child_koh_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_nico_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_child_nico_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_okami_asleep_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_ghosh_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void create_town_spawn_and_camera_controller(void);
void init_animated_town_sprite_b(struct TownObjectRecord *object, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);

#endif
