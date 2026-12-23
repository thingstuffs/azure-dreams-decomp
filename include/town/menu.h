#include "shared/sprite_frame_state.h"
#ifndef TOWN_MENU_H
#define TOWN_MENU_H
struct SpriteFrameState;
struct TownObjectRecord;

#include "common.h"
struct DoorTransitionEffect;
struct SVECTOR;
void copy_menu_point(struct SVECTOR *dst, const struct SVECTOR *src);

#include "shared/catalog_text.h"

struct ItemMenuObject;
struct ItemMenuStateNode;

struct ShopWindow;
s32 load_menu_display_resource(struct ShopWindow *, s32);

/* Functions and data declared for other files. */
struct ObjectPosition;
struct IntVector3;
s32 classify_object_against_bounds(struct TownObjectRecord *object, struct ObjectPosition *position);

void initialize_sprite_defaults(struct TownObjectRecord *body, SpriteFrameState *sprite, s32 mesh_index);

void create_item_category_effect(s32 index, s32 kind);

struct StorageMenuObject;
void set_alternate_menu_entry_coordinates(struct StorageMenuObject *object);

#include "town/shop/storage_menu.h"
void arrange_ten_objects_in_menu_columns(ItemMenuPart **objects);
void update_paged_menu_record(AlternateStorageOwner *menu);

struct ObjectPosition;
struct IntVector3;
struct CollisionBounds;
s32 test_three_axis_box_overlap(struct CollisionBounds *box, struct ObjectPosition *position);

void create_entry_builder_controller(void);
struct TownRectangle;
extern struct TownRectangle *town_script_state_slots[];
struct TownRectangle **reset_script_rect_list(void);
struct TownRectangle **append_scaled_rect_to_script_list(s32 x, s32 y, s32 width, s32 height,
                                                        struct TownRectangle *rectangle);

s32 classify_record_by_state_and_position(struct TownObjectRecord *object, struct ObjectPosition *position);

#include "shared/town_object.h"
#include "shared/entity.h"
struct DungeonItemEntry;
struct ObjectNodeHeader *create_selection_entry_object(struct DungeonItemEntry *item, Fixed1616 source_position[3], s32 alternate_callback);
s16 *get_cached_catalog_glyph(s16 char_code);
struct CardDevSlotDetails;
struct ObjectNodeHeader;
void initialize_menu_overlay_objects(struct CardDevSlotDetails *panel, struct ObjectNodeHeader *owner);
void initialize_randomized_scale_timer(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite);
void update_opposing_scale_effect(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite, s32 unused_3);
u8 is_catalog_entry_available(u8 index);
void no_op_callback_a(struct DoorTransitionEffect *unused_effect, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
s32 store_target_record_value_and_subtype(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);

void advance_effect_ramp_and_spawn_pair(TownObjectRecord *object, struct ObjectPosition *position, struct IntVector3 *origin, SpriteFrameState *sprite);
void draw_random_tinted_quad_pair(struct DoorTransitionEffect *effect);
void draw_segmented_menu_ring(struct ObjectPosition *center_source, s32 radius_a, s32 radius_b, s16 segment_arg);
void initialize_catalog_entry_packets(void);
void initialize_catalog_glyph_cache(void);
void layout_catalog_entry_grid(void);
void reset_linked_value_records(void);

struct CatalogDisplay;
void register_sprite_when_timer_expires(TownObjectRecord *object);
void initialize_catalog_slot_records(void);
void run_record_handler_if_active(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void update_catalog_scroll_availability(struct CatalogDisplay *display);
void update_scale_effect_and_advance(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void set_window_sprite_for_mode(struct TownObjectRecord *owner, struct SpriteFrameState *sprite, s32 mode, s32 flags);

/* Functions defined in this file. */
void spawn_randomized_motion_burst(ObjectPosition *origin);

void start_effect_when_bookshelf_fell(struct TownObjectRecord *object);

#endif
