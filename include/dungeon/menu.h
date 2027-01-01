#ifndef DUNGEON_MENU_H
#define DUNGEON_MENU_H
struct MenuDisplayNode;
struct ItemMenuPart;
struct ObjectNodeHeader;
struct SpritePartTexture;
union CommandSlot;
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
typedef struct MapViewportTransition {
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
    /* 0x2C */ s16 idle_frames; /* frames spent in the reset state without the map view held */
    u8 pad_2E[0x2];
} MapViewportTransition;

enum MapMarkerPhase { MAP_MARKER_WAIT = 0, MAP_MARKER_FADE_IN = 1, MAP_MARKER_SHRINK = 2 };

/* Body of a map marker node: create_map_marker allocates it at a projected map position and installs
 * update_map_marker_reveal, which waits, fades the node sprite's color in to color, shrinks the sprite and
 * finally sets floor_flags in dungeon_floor_flags (the floor marker drawers pass visibility bits such as
 * FLOOR_MONSTERS_VISIBLE and FLOOR_ELEVATOR_VISIBLE). */
typedef struct MapMarkerRevealBody {
    /* 0x00 */ SpriteColor color; /* marker color the sprite fades in to */
    u8 pad_04[0x16];
    /* 0x1A */ s16 phase; /* MapMarkerPhase */
    /* 0x1C */ s16 ticks_left; /* updates left in the current phase */
    u8 pad_1E[0xA];
    /* 0x28 */ s32 floor_flags; /* dungeon_floor_flags bits set when the marker finishes */
    u8 pad_2C[0x2];
    /* 0x2E */ s16 marker_index; /* zero: the creator sets floor flag 0x40000 and the finished marker clears it */
} MapMarkerRevealBody;
struct DungeonMenuSetupBody;
void noop_hud_dispatch(struct DungeonMenuSetupBody *unused_menu, struct MenuDisplayNode *unused_node);
void advance_wrapped_cycle_index(void);
void or_record_list_halfword_flags(struct SpritePartTexture *record, s32 flag_mask);
void build_hud_button_label_widget(s16 icon, s32 x, s32 y, s32 label_and_dismissal_or_width, s16 mirrored,
                                   u16 fade_in_delay);
union CommandSlot *copy_record_list(union CommandSlot *dest, const struct SpritePartTexture *src);
struct ObjectNodeHeader *get_item_view_menu(struct ObjectNodeHeader *parent);
struct ObjectNodeHeader *get_item_view_selection_child(struct ObjectNodeHeader *parent);
char *get_editor_child_text(struct ObjectNodeHeader *node);
void copy_string_to_object_buffer(struct ObjectNodeHeader *object, char *source);
void write_text_and_advance_selection(struct ObjectNodeHeader *node, char *text);
#include "shared/catalog_text.h"
void draw_hud_number_tall(s32 first_number, s32 second_number, u16 width, s16 dest_x, u16 dest_y, s16 mode);
void open_name_entry_grid(struct ObjectNodeHeader *node, s32 resource_kind);
void offset_record_coordinates(struct SpritePartTexture *record, s32 x_offset, s32 y_offset);
void copy_menu_vram_block(void);
void queue_map_markers_with_black_background(MapViewportTransition *transition);
void draw_floor_map_dots(u32 *ordering_table, MapViewportTransition *unused_object);
void append_map_dot_tile(s32 x, s32 y, const SpriteColor *color_data, u32 *submissionTarget);
void retire_menu_object(struct ObjectNodeHeader *header);
void select_active_and_alternate_catalog_values(struct CatalogDisplay *display);
void or_flags_into_record_list(struct SpritePartTexture *record, s32 flags);
void set_record_flags_and_negate_x(struct SpritePartTexture *record, s32 flags);

struct SelectionBlinkBody;
void follow_selection_and_blink_sprite(struct SelectionBlinkBody *blink, ObjectPosition *position,
                                       SpriteFrameState *sprite);

void draw_hud_number_short(s32 first_number, s32 second_number, u16 width, s16 dest_x, u16 dest_y, s16 mode);

/* GTE transforms, frame texture coordinates and placement for the viewport transition sprite. */
typedef struct ViewportSpriteQuadScratch {
    /* 0x00 */ s16 origin_x; /* placement X; the transform translates by it and the projected center subtracts it */
    /* 0x02 */ s16 origin_y; /* placement Y */
    u8 pad_04[0x4];
    /* 0x08 */ s32 tex_u; /* frame texture left U; the low byte of the UV words of the two left corners */
    /* 0x0C */ s32 tex_v; /* frame texture top V */
    /* 0x10 */ s32 tex_width; /* frame texture width, then advanced to the right U */
    /* 0x14 */ s32 tex_height; /* frame texture height, then advanced to the bottom V */
    u8 pad_18[0x8];
    /* 0x20 */ u32 *ordering_table; /* ordering table of the current draw context */
    /* 0x24 */ u16 sprite_flags; /* copy of the sprite's flags */
    u8 pad_26[0x2];
    /* 0x28 */ SVECTOR center_offset; /* offset of the sprite center from its extent, rotated to find the screen center */
    /* 0x30 */ VECTOR scale; /* ScaleMatrix scale vector */
    u8 pad_40[0x8];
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
void update_map_marker_reveal(MapMarkerRevealBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
s32 build_transformed_sprite_quads(MapViewportTransition *draw_area, ObjectPosition *position,
                                   SpriteFrameState *sprite);

void build_item_icon_and_name_widget(struct DungeonItemEntry *item, s32 x, s32 y, s32 dismiss_style, s16 mirrored,
                                     u16 fade_in_delay);
struct ObjectNodeHeader *create_actor_status_panel(ActorRecord *actor);

struct ObjectNodeHeader *create_selection_child_object(struct ObjectNodeHeader *parent_object, s32 type_code,
                                                       char *text);
struct ObjectNodeHeader *create_menu_child_object(struct ObjectNodeHeader *parent, s32 initial_resource_kind);
struct SpritePartTexture *find_record_list_end(struct SpritePartTexture *record);
void *get_name_entry_preset_name(s32 row_id, s32 entry_index);
void show_hud_status_label(char *label);

void copy_cached_hud_rectangle_to_fixed_position(void);
void draw_item_map_markers(void);
void draw_elevator_map_markers(void);
void draw_trap_map_markers(void);
void draw_monster_map_markers(void);
s32 get_packed_tile_height(s16 x, s16 y);
void redraw_map_cell_markers(void);
struct SpritePartCommand;
void set_hud_bar_fill(struct SpritePartCommand *command, s32 hp);
void begin_map_marker_draw(void);
struct DungeonParameters;
extern u8 map_marker_sprite_source[]; /* create_map_marker stores it as the marker sprite source */
extern struct DungeonParameters map_marker_ellipse_parameters; /* the map marker ellipse begin_map_marker_draw gives draw_textured_ellipse */

void create_floor_exit_platform(s32 world_x, s32 world_y);

extern u8 menu_entry_link_order[];
extern u8 menu_entry_link_order_alt[];

struct MenuDisplayNode;
struct MenuDisplayNode *link_indexed_entry_chain(struct MenuDisplayNode *nodes, s32 use_alt_order);

struct ObjectNodeHeader *create_selection_menu_controller(s16 selected_slot);

void switch_selected_preview(struct ObjectNodeHeader *object, s16 new_index);

extern u32 is_text_editor_cursor_at_start(struct ObjectNodeHeader *object);

extern s32 has_text_editor_content(struct ObjectNodeHeader *);

void *create_map_marker(s16 x, s16 y, s32 color, s32 visible_flag, s32 marker_index);

struct MenuTableSetup;
void position_dungeon_menu_base_block(struct MenuTableSetup *setup, s32 alternate_position);

extern char *name_entry_character_pages[];

/* The first argument (icon) of build_hud_button_label_widget selects a button graphic. */
enum HudButtonIcon {
    HUD_BUTTON_NONE = 0, /* Draw the label without allocating a slot for an icon */
    HUD_BUTTON_TRIANGLE = 0x21, /* Draw the top button beside the familiar submenu label */
    HUD_BUTTON_CIRCLE = 0x22, /* Draw the right button by the party or stop-hatching prompt */
    HUD_BUTTON_CROSS = 0x23, /* Draw the bottom button by the menu or hatching prompt */
    HUD_BUTTON_SQUARE = 0x24, /* Draw the left button beside the familiar recall label */
};

/* The fifth argument (compact) of build_hud_button_label_widget controls horizontal layout. */
enum HudButtonLayout {
    HUD_LAYOUT_NORMAL = 0, /* Use the regular text offset and box width */
    HUD_LAYOUT_MIRRORED = 1, /* Flip the sprite horizontally and fit the box to the compact label */
};

/* The fourth widget argument (style) packs the label index below the dismissal predicate index. */
enum HudButtonStyle {
    HUD_STYLE_FAMILIAR_MENU = 0, /* Label of the linked familiar menu */
    HUD_STYLE_FAMILIAR_PARTY = 1, /* Label of the party submenu */
    HUD_STYLE_FAMILIAR_RECALL = 2, /* Label for calling the familiar back */
    HUD_STYLE_FAMILIAR_SELECTION = 3, /* Label of the familiar's selection menu */
    HUD_STYLE_HATCH_TURN = 0x104, /* Show the prompt to spend a turn hatching the egg */
    HUD_STYLE_HATCH_STOP = 0x105, /* Show the prompt to stop hatching the egg */
};

/* Number of preset names per species returned by get_name_entry_preset_name. */
/* Include the built-in names before saved names and skip them when saving duplicates */
#define FAMILIAR_PRESET_COUNT 5

/* The mode argument of draw_hud_number_short and draw_hud_number_tall selects padding. */
enum HudNumberPadding {
    HUD_NUMBER_PAD_SEPARATE = 0, /* Use separate short and tall padding glyphs for nondigits */
    HUD_NUMBER_PAD_ZERO = 1, /* Use the digit zero for nondigits in the HP and maximum HP fields */
};

#endif
