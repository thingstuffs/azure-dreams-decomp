#ifndef ENGINE_GRAPHICS_H
#define ENGINE_GRAPHICS_H
#include "shared/sprite_part_command.h"

#include "engine/graphics/sprite_packet.h"

/* Prototypes of the functions defined in src/engine/graphics/. */

#include "engine/graphics/sprite_list.h"
#include "engine/graphics/image_commands.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgte_matrix.h"
#include "shared/vector.h"

struct CachedActorMessage;
struct ScriptController;
struct GameView;

struct ItemMenuPart;
void apply_display_vector_defaults(struct ItemMenuPart **objects, s32 object_count);

struct ObjectPosition;
struct SpriteFrameState;
struct WindowCursorBody;
struct TextGlyphBody;
s32 build_text_glyph_sprites(struct TextGlyphBody *first_text, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite);
struct FrameState;
struct SVECTOR;
struct MenuDisplayNode;
struct DispatchVramRow;
struct SpritePartCommand;
struct SpriteBundle;
struct SpriteSheetImage;
struct POLY_FT4;
struct POLY_GT4;
struct MenuSelectionBody;
struct ColorCommand;
struct GradientRectCommands;
struct OutlinedGradientCommands;
struct CdCueSequenceFrame;

/* advance_timed_tagged_stream.c */
s32 advance_timed_tagged_stream(struct FrameState *stream);

/* apply_display_block_defaults.c */
void apply_display_block_defaults(void *table, s32 node_count);

/* The projected corners already occupy the XY slots of a shaded quad.
 * Flat quads and three-point lines compact them in the same buffer. */
typedef struct DisplayQuadPacket {
    u8 link[3];
    u8 word_count;
    SpriteColor color0;
    s32 xy0;
    SpriteColor color1;
    s32 xy1;
    SpriteColor color2;
    s32 xy2;
    SpriteColor color3;
    s32 xy3;
} DisplayQuadPacket;

typedef struct DisplayFlatPacket {
    u8 link[3];
    u8 word_count;
    SpriteColor color;
    PackedScreenPoint xy0;
    PackedScreenPoint xy1;
    PackedScreenPoint xy2;
    PackedScreenPoint xy3; /* terminator for a three-point line */
} DisplayFlatPacket;

/* A flat quad and behind it in memory its draw mode. The quad is linked first: AddPrim then puts the mode ahead of it
 * for the GPU. */
typedef struct QuadWithDrawMode {
    DisplayFlatPacket quad;
    DR_MODE mode;
} QuadWithDrawMode;

/* display_command_packets_and_traversal.c */
union CommandSlot *build_tinted_command_packet(SpriteColor *tint0, SpriteColor *tint1, void *packet,
                                               union CommandSlot *command_cursor, union CommandSlot *slot,
                                               s32 *packet_count);

/* begin_sprite_resource_load.c */
struct SpriteBundle *begin_sprite_resource_load(s32 species, s32 *callback_state);

/* build_gouraud_quad_packet.c */
union CommandSlot *build_gouraud_quad_packet(SpriteColor *tint_a, SpriteColor *tint_b, struct POLY_GT4 *packet,
                                             union CommandSlot *command_cursor, SpritePartTexture *command);

/* build_screen_outline.c */
void build_screen_outline(struct GameView *view, SVECTOR *points, s32 depth);

/* world_to_local_position.c */
void world_to_local_position(SVECTOR *position, SVECTOR *local_position);

struct CdReadCommand;
/* build_sprite_image_read_descriptor.c */
struct CdReadCommand *build_sprite_image_read_descriptor(s16 entry_id, struct SpriteSheetImage *destination);

/* build_sprite_metadata_read_descriptor.c */
struct CdReadCommand *build_sprite_metadata_read_descriptor(s16 record_id, struct SpriteBundle *destination);

/* build_tinted_gradient_rect.c */
struct RECT;
union CommandSlot *build_tinted_gradient_rect(union CommandSlot *command, const struct RECT *rect,
                                              const SpriteColor *tint);

/* clear_alternate_texture_regions.c */
void clear_alternate_texture_regions(s16 use_alt_rect);

/* load_town_sprite_bundle_and_clear_alternates.c */
void load_town_sprite_bundle_and_clear_alternates(void);

/* clear_script_controller_requests.c */
void clear_script_controller_requests(struct ScriptController *controller);

/* convert_hsv_to_rgb.c */
SpriteColor *convert_hsv_to_rgb(u32 hue, s32 saturation, s32 value, SpriteColor *out);

/* update_blinking_cursor_with_bright_idle.c */
void update_blinking_cursor_with_bright_idle(struct WindowCursorBody *cursor, struct ObjectPosition *unused_position,
                                             struct SpriteFrameState *sprite);

/* copy_processed_vram_tile_backward.c */
s32 copy_processed_vram_tile_backward(s32 clut_id);

/* decompress_lz.c */
u8 *decompress_lz(u8 *src, void *output);
u8 *func_8004068C(u8 *src, u8 *dst);

/* dispatch_registered_draw_callbacks.c */
void dispatch_registered_draw_callbacks(void);

/* clear_and_draw_paired_text_rows.c */
void clear_and_draw_paired_text_rows(s16 row, struct CdCueSequenceFrame *frame);

/* draw_glyph_row.c */
void draw_glyph_row(s32 x, s32 y, s32 spacing_index, u8 *glyph_codes);

/* draw_shaded_horizontal_line.c */
void draw_shaded_horizontal_line(s16 x, s16 y, s16 width, s16 shade_step);

/* draw_sprite_clipped.c */
void draw_sprite_clipped(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite, s16 depth_bias);

/* draw_sprite_list.c */
void draw_sprite_list(void);

/* draw_sprite_parts.c */
void draw_sprite_parts(void *unused, SpriteFrameState *sprite, s32 ot_depth);

/* draw_tinted_node_sprites.c */
void draw_tinted_node_sprites(void *parent, struct MenuDisplayNode *node);

/* draw_tinted_node_sprites_scratch.c */
s32 draw_tinted_node_sprites_scratch(void *body, struct ObjectPosition *unused_position, struct MenuDisplayNode *node);
int func_8004CAA0(void *forwarded_ptr, int unused_arg, void *second_ptr);

/* emit_gpu_packets.c */
struct DisplayCommand;
void *emit_gpu_packets(u32 *ot, SpriteFrameState *sprite, union CommandSlot **command_cursor, struct POLY_FT4 *quad);

/* fill_primitive_pair.c */
void *fill_primitive_pair(struct ColorCommand *line, const struct RECT *rect);

/* fill_vram_rect.c */
void fill_vram_rect(s16 x, s16 y, s16 width, s16 height, u8 red, u8 green, u8 blue);

/* find_flagged_record_by_id.c */
struct SpritePartCommand *find_flagged_record_by_id(struct SpritePartCommand *entry, u32 target_id);

/* move_glyph_to_grid_position.c */
void move_glyph_to_grid_position(u8 *image_code, s16 grid_x, s16 grid_y, s32 spacing, s16 base_x, s16 base_y,
                                 s32 unused_mode);

/* get_sprite_attachment_vector.c */
struct SpritePartCommand *func_8003DF74(struct SpritePartCommand *table, struct SpriteFrameState *entity,
                                        SVECTOR *out_vec, s16 entry_id);
struct SpritePartCommand *get_sprite_attachment_vector(struct SpritePartCommand *table, struct SpriteFrameState *sprite,
                                                       SVECTOR *out_vec, s16 entry_id);

/* reset_scene_and_begin_resource_loading.c */
void reset_scene_and_begin_resource_loading(void);

/* reset_scene_and_begin_object_loading.c */
void reset_scene_and_begin_object_loading(void);

/* reset_script_controller_for_mode.c */
void reset_script_controller_for_mode(struct ScriptController *controller, s32 mode);

/* init_panel_prims.c */
void init_panel_prims(struct OutlinedGradientCommands *commands);

/* init_shaded_line_sprite_templates.c */
void init_shaded_line_sprite_templates(void);

/* load_and_upload_sprite_resource.c */
void load_and_upload_sprite_resource(s16 entity_type);

/* load_and_register_sprite_resource.c */
void load_and_register_sprite_resource(s16 entity_id);

/* move_vram_rect.c */
void move_vram_rect(s16 x, s16 y, s16 width, s16 height, s32 move_x, s32 move_y);

/* multiply_rgb_tint_saturated.c */
void *multiply_rgb_tint_saturated(u8 *color, SpriteColor *tint);

/* build_elliptical_triangle_fan.c */
struct EllipseFanCommand;
/* The fan replaces the projected quad in place. The vertices and colors
 * are copied a word at a time. Only the shaded packet repeats the color. */
typedef struct FlatFanTriangle {
    u32 tag;
    SpriteColor color;
    PackedScreenPoint center;
    PackedScreenPoint edge_start;
    PackedScreenPoint edge_end;
} FlatFanTriangle;

typedef struct ShadedFanTriangle {
    u32 tag;
    SpriteColor center_color;
    PackedScreenPoint center;
    SpriteColor start_color;
    PackedScreenPoint edge_start;
    SpriteColor end_color;
    PackedScreenPoint edge_end;
} ShadedFanTriangle;

/* UNION: build_elliptical_triangle_fan reads the corners of the projected quad and writes the fan's triangles over the same
 * packet memory. */
typedef union FanPacket {
    POLY_FT4 quad;
    ShadedFanTriangle shaded;
    FlatFanTriangle flat;
} FanPacket;

struct PacketColorWords;
union CommandSlot *build_elliptical_triangle_fan(SpriteColor *tint_a, SpriteColor *tint_b, FanPacket *primitives,
                                                 union CommandSlot *record, struct EllipseFanCommand *style,
                                                 s32 *out_count, s32 shaded);

/* read_vram_blocks_to_buffer.c */
void decompress_image_from_vram_blocks(void);

/* refresh_vram_blocks_on_flag.c */
void read_vram_blocks_when_task_done(struct CachedActorMessage *message);

/* register_sprite_slot.c */
void register_sprite_slot(struct SpriteFrameState *sprite, s32 index);

/* reset_callbacks_and_clear_vram.c */
void reset_callbacks_and_clear_vram(void);

/* reset_graphics_state.c */
void reset_resources_scripts_and_images(void);

/* load_indexed_sprite_bundle.c */
struct SpriteBundle **load_indexed_sprite_bundle(s32 resource_id);
struct SpriteBundle **load_dungeon_sprite_bundle(void);
struct SpriteBundle **load_town_sprite_bundle(void);
struct SpriteBundle **load_alternate_town_sprite_bundle(void);

/* transform_sprite_attachment_point.c */
void transform_sprite_attachment_point(struct SpriteFrameState *sprite, SpritePartCommand *point,
                                       struct SVECTOR *attachment_point);

/* copy_and_scale_screen_outline_points.c */
void copy_and_scale_screen_outline_points(void);

/* begin_transition_texture_read.c */
void begin_transition_texture_read(unsigned char *image_ready);

/* init_orbit_motion_sprite.c */
struct ObjectNodeHeader;
struct Controller;
void init_orbit_motion_sprite(struct ObjectNodeHeader *object, struct Controller *owner);

/* load_scene_texture_and_data.c */
void load_scene_texture_and_data(s8 *status);

/* load_variant_texture_set.c */
void load_variant_texture_set(void);

/* set_selection_menu_opening_ratio.c */
void set_selection_menu_opening_ratio(struct MenuDisplayNode *gauge, s32 numerator, s32 denominator);

/* advance_selection_menu_opening.c */
void update_selection_menu_opening(struct MenuSelectionBody *menu, struct ObjectPosition *position,
                                   struct MenuDisplayNode *gauge);

/* sprite_projection.c */
void project_sprite_commands(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                             s16 depth_bias);

/* set_display_chain_semi_transparency.c */
struct DisplayCommand;
void set_display_chain_semi_transparency(struct DisplayCommand *record, s32 enable_semi_trans);

/* service_sound_on_vsync_elapsed_change.c */
s32 service_sound_on_vsync_elapsed_change(s32 mask_mode);

/* upload_dispatch_entry_vram_rows.c */
void upload_dispatch_entry_vram_rows(u16 entry_index);

/* pack_sprite_textures_for_scene.c */
void pack_sprite_textures_for_scene(struct SpritePartCommand *entries, struct SpriteBundle **bundle_slot);

/* upload_entry_textures_narrow.c */
void upload_entry_textures_narrow(struct SpritePartCommand *entries, struct SpriteBundle **bundle_slot);

/* upload_entry_textures_wide.c */
void upload_entry_textures_wide(struct SpritePartCommand *entries, struct SpriteBundle **bundle_slot);

/* upload_tile_image_blocks.c */
void upload_tile_image_blocks(u32 *image, s32 tile_id, s32 num_blocks);

/* upload_three_color_gradient_palette.c */
void upload_three_color_gradient_palette(s32 palette_slot, u8 *rgb_start, u8 *rgb_mid, u8 *rgb_end, s32 blend_row,
                                         s32 semitrans_end);

/* upload_vram_entry_array.c */
void upload_vram_entry_array(struct DispatchVramRow *entries);

/* upload_vram_row_and_cache.c: palettes of 16 colours to the place of a palette id. */
#define PALETTES_NOT_SENT 1 /* only remember them */
#define PALETTES_NOT_KEPT 2 /* do not remember them in vram_row_upload_cache */
void upload_vram_row_and_cache(void *colors, s32 clut_id, s32 block_count, s32 skip_flags);

/* Data declarations. */
extern u16 cached_vsync_elapsed;
extern RECT image_block_upload_rect; /* the place of the image block that is sent; only x and y change */
#include "engine/texture/packing_state.h"
extern s32 primitive_pair_primary_color;
extern s32 primitive_pair_secondary_color;
extern s32 sprite_command_depth_scale;

void step_actor_animation(SpriteFrameState *sprite, s32 slot_index);

struct Controller;
void init_arc_motion_sprite(struct ObjectNodeHeader *object, struct Controller *owner);

extern SpritePartCommand shaded_line_render_templates[16];

/* The value argument to convert_hsv_to_rgb sets the brightest channel. */
#define HSV_VALUE_MAX 0xFF /* Full brightness */

/* The use_alt_rect argument of clear_alternate_texture_regions selects the rectangle and palette rows. */
enum TextureClearRegion {
    TEXTURE_CLEAR_SHIELD = 0, /* Clear the shield rectangle and both palette rows at CLUT x 16 */
    TEXTURE_CLEAR_WEAPON = 1, /* Clear the wand or weapon rectangle and both palette rows at CLUT x 0 */
    TEXTURE_CLEAR_TAKO = 2, /* Tako cleanup selects the same nonzero branch as the weapon rectangle */
};

/* The shaded argument selects the triangle format for build_elliptical_triangle_fan. */
enum FanShading {
    FAN_FLAT = 0, /* One color, so no rim color record follows */
    FAN_SHADED = 1, /* Use shaded triangles and read an extra record for the rim color */
};

/* A palette block contains a fixed number of 16-bit colors for four-bit pixels. */
#define PALETTE_BLOCK_SHIFT 4 /* Convert a palette block count to a color count by shifting left */

/* The id_mode argument selects the elapsed field bits used by the sound service. */
#define SOUND_VSYNC_WIDE_ID 2 /* Compare and cache nine bits of elapsed timing when servicing queued sound */

#endif
