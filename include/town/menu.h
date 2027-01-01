#include "shared/sprite_frame_state.h"
#ifndef TOWN_MENU_H
#define TOWN_MENU_H
struct SpriteFrameState;
struct TownObjectRecord;

#include "common.h"
struct DoorTransitionEffect;
struct SVECTOR;
void copy_vertex_xyz(struct SVECTOR *dst, const struct SVECTOR *src);

#include "shared/catalog_text.h"

struct ItemMenuObject;

struct ShopWindow;
s32 alloc_shop_window_widgets(struct ShopWindow *, s32);

/* Shared town object, menu, catalog and effect routines. */
struct ObjectPosition;
struct IntVector3;
s32 classify_object_by_spawn_flags_and_window(struct TownObjectRecord *object, struct ObjectPosition *position);

void init_and_register_lit_mesh(struct TownObjectRecord *body, struct LitMeshSprite *mesh, s32 mesh_index);

void create_item_category_effect(s32 index, s32 kind);

struct StorageMenuObject;
void position_storage_menu_cursor_pair(struct StorageMenuObject *object);

#include "town/shop/storage_menu.h"
void arrange_ten_objects_in_menu_columns(ItemMenuPart **objects);
void refresh_storage_page_slots_and_indicators(AlternateStorageOwner *menu);

struct ObjectPosition;
struct IntVector3;
struct CollisionBounds;

struct TownRectangle;
extern struct TownRectangle *town_script_state_slots[];
struct TownRectangle **reset_script_rect_list(void);
struct TownRectangle **append_scaled_rect_to_script_list(s32 x, s32 y, s32 width, s32 height,
                                                         struct TownRectangle *rectangle);

s32 classify_town_object_by_flag_and_view(struct TownObjectRecord *object, struct ObjectPosition *position);

#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/fixed_vector.h"
struct DungeonItemEntry;
struct ObjectNodeHeader *move_inventory_item_into_town_object(struct DungeonItemEntry *item,
                                                              FixedVector3 *source_position, s32 use_alternate);
s16 *get_cached_catalog_glyph(u16 char_code);
struct CardDevSlotDetails;
struct ObjectNodeHeader;
void init_randomized_scale_timer(TownObjectRecord *object, ObjectPosition *unused_position,
                                 SpriteFrameState *unused_sprite);
void update_opposing_scale_effect(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                  s32 unused_3);
u8 is_catalog_entry_available(u8 index);
void noop_door_transition_hook(struct DoorTransitionEffect *unused_effect, struct ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite);
s32 store_target_item_amount_and_subtype_word(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);

void update_effect_ramp_and_spawn_pair(TownObjectRecord *object, struct ObjectPosition *unused_object,
                                       struct IntVector3 *origin, SpriteFrameState *sprite);
void draw_random_tinted_triangle_outlines(struct DoorTransitionEffect *effect);
void draw_fading_ring(struct ObjectPosition *center_source, s32 lit_radius, s32 black_radius, s16 shade);
void init_catalog_entry_packets(void);
void init_catalog_glyph_cache(void);
void layout_catalog_entry_grid(void);
void bind_catalog_detail_parts_facing_front(void);

struct CatalogDisplay;
void register_sprite_when_timer_expires(TownObjectRecord *object);
void init_catalog_slot_records(void);
void run_record_handler_if_active(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void update_catalog_scroll_availability(struct CatalogDisplay *display);
void update_scale_effect_and_advance(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void set_familiar_sprite_by_subtype_and_flags(struct TownObjectRecord *owner, struct SpriteFrameState *sprite,
                                              s32 subtype, s32 flags);

void spawn_randomized_motion_burst(ObjectPosition *origin);

void start_effect_when_bookshelf_fell(struct TownObjectRecord *object);
void bind_catalog_detail_parts_turned_away(void);
void restore_catalog_detail_handlers(struct CatalogDisplay *unused_display);
void save_and_hide_catalog_detail_handlers(struct CatalogDisplay *unused_display);
void reset_catalog_lookup_count(void);

/* Both town object classifiers report whether spawn flags or visibility exclude an object. */
enum TownBoundsResult {
    TOWN_BOUNDS_KEEP = 0, /* Keep the object when the spawn test passes and the view permits it or is bypassed */
    TOWN_BOUNDS_SPAWN_DISABLED = 1, /* Report that the resident bit no longer allows this object to spawn */
    TOWN_BOUNDS_OUT_OF_VIEW = 2, /* Report that both the object and its origin are outside the view */
};

#endif
