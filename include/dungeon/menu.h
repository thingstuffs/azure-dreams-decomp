#ifndef DUNGEON_MENU_H
#define DUNGEON_MENU_H
struct ItemMenuPart;
struct ObjectNodeHeader;
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
struct CatalogDisplay;
#include "sdk/libgpu_types.h"
/* Body of the type 0x12 viewport transition node: create_viewport_transition_object allocates it, installs
 * update_viewport_transition as its update callback and build_transformed_sprite_quads as its draw callback.
 * The creator copies each x/y and width/height pair from the viewport configuration words at
 * 0x80013630/0x80013634 as one word; the callbacks read and write the halves. */
typedef struct InactiveTypeTwelveObjectBody {
    u8 pad_00[0x4];
    /* 0x04 */ s16 view_x; /* current viewport left, eased toward target_x */
    /* 0x06 */ s16 view_y; /* current viewport top, eased toward target_y */
    /* 0x08 */ s16 view_width; /* current viewport width, eased toward target_width */
    /* 0x0A */ s16 view_height; /* current viewport height, eased toward target_height */
    /* 0x0C */ s16 target_x; /* configured viewport left */
    /* 0x0E */ s16 target_y; /* configured viewport top */
    /* 0x10 */ s16 target_width; /* configured viewport width */
    /* 0x12 */ s16 target_height; /* configured viewport height */
    /* 0x14 */ s16 target_center_x; /* configured sprite center X that the follow state eases toward */
    /* 0x16 */ s16 target_center_y; /* configured sprite center Y that the follow state eases toward */
    /* 0x18 */ s16 unk_18;
    /* 0x1A */ s16 state; /* viewport transition state */
    /* 0x1C */ s16 frames_left; /* frames left in the current easing step or hold */
    /* 0x1E */ s16 target_scale; /* sprite scale that the follow state eases toward; stepped by 0x1000 */
    u8 pad_20[0xC];
    /* 0x2C */ u16 idle_frames; /* frames spent in the reset state without the map view held */
    u8 pad_2E[0x2];
} InactiveTypeTwelveObjectBody;
/* Body of a map marker node: create_map_marker allocates it at a projected map position and installs
 * update_map_marker_reveal, which waits, fades the node sprite's color in to color, shrinks the sprite and
 * finally sets floor_flags in dungeon_floor_flags (the floor marker drawers pass visibility bits such as
 * FLOOR_MONSTERS_VISIBLE and FLOOR_ELEVATOR_VISIBLE). */
typedef struct MapMarkerRevealBody {
    /* 0x00 */ SpriteColor color; /* marker color the sprite fades in to */
    u8 pad_04[0x16];
    /* 0x1A */ s16 phase; /* 0 wait, 1 fade in, 2 shrink and finish */
    /* 0x1C */ u16 ticks_left; /* updates left in the current phase */
    u8 pad_1E[0xA];
    /* 0x28 */ s32 floor_flags; /* dungeon_floor_flags bits set when the marker finishes */
    u8 pad_2C[0x2];
    /* 0x2E */ s16 mode; /* zero: the creator sets floor flag 0x40000 and the finished marker clears it */
} MapMarkerRevealBody;
void hud_dispatch_no_op(void *object, struct ItemMenuPart *slot_data);
void advance_wrapped_cycle_index(void);
void or_record_list_halfword_flags(void *record, s32 flag_mask);
void build_floating_number_widget(s16 icon, s32 value_a, s32 value_b, s32 style, s16 compact, u16 unused_flags);
void *copy_record_list(void *dest, void *src);
struct ObjectNodeHeader *get_work_value(struct ObjectNodeHeader *parent);
struct ObjectNodeHeader *get_second_work_value(struct ObjectNodeHeader *parent);
char *get_work_value_third(struct ObjectNodeHeader *node);
void copy_string_to_object_buffer(struct ObjectNodeHeader *object, char *source);
void write_text_and_advance_selection(struct ObjectNodeHeader *node, char *text);
void draw_cached_catalog_text(u8 *text, s16 start_x, s16 y);
void draw_hud_number_tall(s32 first_number, s32 second_number, u16 width, s16 y, u16 x, s16 mode);
void draw_vram_glyph_text(u8 *text, s16 x, s16 y);
void initialize_menu_object_state(struct ObjectNodeHeader *node, s32 initial_value);
void offset_record_coordinates(u8 *record, s32 x_offset, s32 y_offset);
void copy_menu_vram_block(void);
void queue_black_draw_buffer_rectangle(InactiveTypeTwelveObjectBody *object);
void draw_nearby_map_markers(void *ordering_table, InactiveTypeTwelveObjectBody *unused_object);
void append_map_dot_tile(s32 x, s32 y, const SpriteColor *color_data, void *submissionTarget);
void retire_menu_object(struct ObjectNodeHeader *header);
void select_paired_value_tables(struct CatalogDisplay *record);
struct SpritePartTexture;
void or_flags_into_record_list(struct SpritePartTexture *record, s32 flags);
void set_record_flags_and_negate_x(u8 *record, s32 flags);


struct SelectionBlinkBody;
void follow_selection_and_blink_sprite(struct SelectionBlinkBody *blink, ObjectPosition *position, SpriteFrameState *draw_state);


void draw_hud_number_short(s32 first, s32 second, u16 width, s16 y, u16 x, s16 mode);

/* GTE transforms, frame texture coordinates and placement for the viewport transition sprite. */
typedef struct ViewportSpriteQuadScratch {
    /* 0x00 */ u16 origin_x; /* placement X; the transform translates by it and the projected center subtracts it */
    /* 0x02 */ u16 origin_y; /* placement Y */
    u8 pad_04[0x4];
    /* 0x08 */ s32 tex_u; /* frame texture left U; shifted into the packed UV words */
    /* 0x0C */ s32 tex_v; /* frame texture top V */
    /* 0x10 */ s32 tex_width; /* frame texture width, then advanced to the right U */
    /* 0x14 */ s32 tex_height; /* frame texture height, then advanced to the bottom V */
    u8 pad_18[0x8];
    /* 0x20 */ u32 *ordering_table; /* ordering table of the current draw context */
    /* 0x24 */ u16 sprite_flags; /* copy of the sprite's flags */
    u8 pad_26[0x2];
    /* 0x28 */ SVECTOR center_offset; /* offset of the sprite center from its extent, rotated to find the screen center */
    /* 0x30 */ IntVector3 scale; /* ScaleMatrix scale vector */
    u8 pad_3C[0xC];
    /* 0x48 */ s32 unk_48;
    u8 pad_4C[0x24];
    /* 0x70 */ SVECTOR corners[4]; /* the four frame corners passed to RotTransSV */
    u8 pad_90[0x4];
    /* 0x94 */ s32 gte_flags; /* RotTransSV flag output */
    /* 0x98 */ SVECTOR rotation; /* RotMatrix angles; only the view angle is nonzero */
    u8 pad_A0[0x30];
    /* 0xD0 */ MATRIX transform; /* rotation, scale and placement translation */
    u8 pad_F0[0x10];
    /* 0x100 */ SVECTOR center; /* transformed sprite center, with X and Y made relative to the placement */
} ViewportSpriteQuadScratch;
#define VIEWPORT_SPRITE_QUAD_SCRATCH ((ViewportSpriteQuadScratch *)0x1F800000)

/* Callback entry points. */
void update_map_marker_reveal(MapMarkerRevealBody *state, ObjectPosition *unused, SpriteFrameState *sprite);
s32 build_transformed_sprite_quads(InactiveTypeTwelveObjectBody *draw_area, ObjectPosition *placement, SpriteFrameState *sprite);

/* Functions and data declared for other files. */
void build_owned_floating_number_widget(struct DungeonItemEntry *owner, s32 value_a, s32 value_b, s32 style, s16 compact, u16 flags);
void *create_actor_status_panel(ActorRecord *owner);

struct ObjectNodeHeader *create_selection_child_object(struct ObjectNodeHeader *parent_object, s32 type_code, char *text);
void *create_menu_child_object(struct ObjectNodeHeader *parent, s32 descriptor_value);
struct SpritePartTexture *find_record_list_end(struct SpritePartTexture *record);
void *get_mapped_menu_table_entry(s32 row_id, s32 entry_index);
void wrap_position_and_set_state_value(char *label);

void copy_cached_hud_rectangle_to_fixed_position(void);
void draw_item_map_markers(void);
void draw_elevator_map_markers(void);
void draw_trap_map_markers(void);
void draw_monster_map_markers(void);
s32 get_packed_tile_height(s16 x, s16 y);
void redraw_map_cell_markers(void);
struct SpritePartCommand;
void set_hud_bar_fill(struct SpritePartCommand *command, s32 input_value);
void begin_map_marker_draw(void);
struct DungeonParameters;
extern u8 map_marker_sprite_source[]; /* create_map_marker stores it as the marker sprite source */
extern struct DungeonParameters map_marker_ellipse_parameters; /* the map marker ellipse begin_map_marker_draw gives draw_textured_ellipse */

void create_map_position_object(s32 world_x, s32 world_z);

extern u8 menu_entry_link_order;
extern u8 menu_entry_link_order_alt[];
extern RECT hud_vram_copy_source_rect;
extern RECT menu_vram_copy_source_rect;

struct CardDisplayNode;
struct CardDisplayNode *link_indexed_entry_chain(struct CardDisplayNode *nodes, s32 use_alt_order); /* MenuDisplayNode, shared/menu_display.h */

void *create_selection_menu_controller(s16 initialValue);

void switch_selected_preview(struct ObjectNodeHeader *object, s16 new_index);

extern u32 has_available_object(struct ObjectNodeHeader *object);

extern s32 has_text_editor_content(struct ObjectNodeHeader *);

void *create_map_marker(s32 x, s32 y, s32 initial_value, s32 update_param, s32 mode);

struct MenuTableSetup;
void set_attached_object_position(struct MenuTableSetup *setup, s32 alternate_position);

/* Resident calls into the decoded menu at 0x80016000.
 * release_menu_entry_object and get_menu_actor_mask use the menu image's own symbols. */
void func_8001832C(struct ObjectNodeHeader *object);
s32 func_800213AC(void);

extern char *name_entry_character_pages[];
#endif
