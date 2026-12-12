#ifndef ENGINE_GRAPHICS_H
#define ENGINE_GRAPHICS_H
/* Prototypes of the functions defined in src/engine/graphics/ (one true prototype each; maintained by tools/headers). */

#include "engine/graphics/sprite_list.h"
#include "engine/graphics/image_commands.h"
#include "common.h"
#include "engine/graphics/sprite_attachments.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgte_matrix.h"

struct ScriptController;
struct GameView;

struct ItemMenuPart;
void apply_display_vector_defaults(struct ItemMenuPart **objects, s32 object_count);

struct ObjectPosition;
struct SpriteFrameState;
struct WindowCursorBody;
struct FrameState;
struct Prim12;
struct SVECTOR;
struct CardDisplayNode;
struct DispatchVramRow;
struct SpritePartCommand;
struct S_80047694;
struct S_80047784;
struct POLY_FT4;
struct POLY_GT4;
struct TexturedCommand;
struct MenuSelectionBody;
struct PrimitivePairEntry;
struct CdCueSequenceFrame;

/* advance_timed_tagged_stream.c */
s32 advance_timed_tagged_stream(struct FrameState *state);

/* apply_block_template_to_nodes.c */
void apply_display_block_defaults(void *table, s32 node_count);

/* The 0x80 display command encodes the texture window size minus one. */
typedef struct TextureWindowCommand {
    u8 flags;
    u8 code;
    u8 pad_02[6];
    u8 x;
    u8 y;
    u8 width_minus_one;
    u8 height_minus_one;
} TextureWindowCommand;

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
    s32 xy0;
    s32 xy1;
    s32 xy2;
    s32 xy3; /* terminator for a three-point line */
} DisplayFlatPacket;

/* apply_command_colors.c */
void *apply_command_colors(SpriteColor *tint0, void *tint1, void *packet, void *record, void *command, s32 *count);

/* begin_sprite_resource_load.c */
void *begin_sprite_resource_load(s32 packed_code, s32 *callback_state);

/* build_gouraud_quad_packet.c */
void *build_gouraud_quad_packet(SpriteColor *tint_a, SpriteColor *tint_b, struct POLY_GT4 *packet,
                                void *record, struct TexturedCommand *command);

/* build_screen_outline.c */
void build_screen_outline(struct GameView *view, SVECTOR *points, s32 depth);

/* world_to_local_position.c */
void world_to_local_position(SVECTOR *position, SVECTOR *local_position);

/* build_sprite_image_read_descriptor.c */
s32 *build_sprite_image_read_descriptor(s16 entry_id, s32 request_arg);

/* build_sprite_metadata_read_descriptor.c */
s32 *build_sprite_metadata_read_descriptor(s16 record_id, s32 packed_value);

/* build_tinted_gradient_rect.c */
struct RECT;
void *build_tinted_gradient_rect(u8 *cmd, const struct RECT *rect, const SpriteColor *tint);
void *func_800499E8(u8 *cmd, const struct RECT *rect, const SpriteColor *tint);

/* clear_alternate_texture_regions.c */
void clear_alternate_texture_regions(s16 use_alt_rect);

/* clear_alternate_texture_regions_second.c */
void load_town_sprite_bundle_and_clear_alternates(void);

/* clear_graphics_record.c */
void clear_graphics_record(struct ScriptController *controller);

/* convert_hsv_to_rgb.c */
u8 *convert_hsv_to_rgb(u32 hue, s32 saturation, s32 value, u8 *out);

/* copy_texture_descriptor_with_page_offsets.c */
void update_blinking_cursor_with_bright_idle(struct WindowCursorBody *input, struct ObjectPosition *unused, struct SpriteFrameState *output);

/* copy_processed_vram_tile_backward.c */
s32 copy_processed_vram_tile_backward(s32 tile_index);

/* decompress_lz.c */
u8 *decompress_lz(u8 *src, u8 *dst);
u8 *func_8004068C(u8 *src, u8 *dst);

/* dispatch_registered_draw_callbacks.c */
void dispatch_registered_draw_callbacks(void);

/* draw_double_byte_text.c */
void clear_and_draw_paired_text_rows(s16 row, struct CdCueSequenceFrame *frame);

/* draw_glyph_row.c */
void draw_glyph_row(s32 x, s32 y, s32 spacing_index, u8 *glyph_codes);

/* draw_lit_mesh.c */
void draw_lit_mesh(void *body, struct ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);

/* draw_shaded_horizontal_line.c */
void draw_shaded_horizontal_line(s16 x, s16 y, s16 width, s16 shade_step);

/* draw_sprite_clipped.c */
void draw_sprite_clipped(void *context, struct ObjectPosition *position, struct SpriteFrameState *sprite, s16 depth_bias);

/* draw_sprite_list.c */
void draw_sprite_list(void);

/* draw_sprite_parts.c */
void draw_sprite_parts(void *unused, SpriteFrameState *sprite, s32 ot_depth);

/* draw_tinted_node_sprites.c */
void draw_tinted_node_sprites(u8 *parent, struct CardDisplayNode *node);

/* draw_tinted_node_sprites_scratch.c */
int draw_tinted_node_sprites_scratch(void *forwarded_ptr, int unused_arg, struct CardDisplayNode *node);
int func_8004CAA0(void *forwarded_ptr, int unused_arg, void *second_ptr);

/* emit_gpu_packets.c */
struct DisplayCommand;
void *emit_gpu_packets(u32 *ot, SpriteFrameState *source, struct DisplayCommand **anchor, u8 *entry);

/* fill_primitive_pair.c */
void *fill_primitive_pair(struct PrimitivePairEntry *entry, const struct RECT *rect);

/* fill_vram_rect.c */
void fill_vram_rect(s16 x, s16 y, s16 width, s16 height, u8 red, u8 green, u8 blue);

/* find_flagged_record_by_id.c */
struct SpriteAttachmentEntry *find_flagged_record_by_id(struct SpriteAttachmentEntry *entry, u32 target_id);

/* get_glyph_vram_rectangle.c */
void move_glyph_to_grid_position(u8 *image_code, s16 grid_x, s16 grid_y, s32 spacing, s16 base_x, s16 base_y, s32 unused_mode);

/* get_sprite_attachment_vector.c */
struct SpriteAttachmentEntry *func_8003DF74(struct SpriteAttachmentEntry *table, struct SpriteFrameState *entity, SVECTOR *out_vec, s16 entry_id);
struct SpriteAttachmentEntry *get_sprite_attachment_vector(struct SpriteAttachmentEntry *table, struct SpriteFrameState *entity, SVECTOR *out_vec, s16 entry_id);

/* init_frame_buffers.c */
void init_frame_buffers(void);

/* init_frame_buffers_for_scene.c */
void init_frame_buffers_for_scene(void);

/* init_graphics_state_fields.c */
void init_graphics_state_fields(struct ScriptController *controller, s32 mode);

/* init_panel_prims.c */
void init_panel_prims(struct PrimitivePairEntry *object);

/* init_sixteen_packed_templates.c */
void init_sixteen_packed_templates(void);

/* init_tpage_prims.c */
struct Prim12 *init_tpage_prims(struct Prim12 *prim);

/* load_and_upload_sprite_resource.c */
void load_and_upload_sprite_resource(s16 entity_type);

/* load_three_slot_sprite_resource.c */
void load_three_slot_sprite_resource(s16 entity_id);

/* move_vram_rect.c */
void move_vram_rect(s16 x, s16 y, s16 width, s16 height, s32 move_x, s32 move_y);

/* multiply_rgb_tint_saturated.c */
void *multiply_rgb_tint_saturated(u8 *color, SpriteColor *tint);

/* multiply_rgb_tint_saturated_second.c */
struct EllipseFanCommand;
/* The fan replaces the projected quad in place. The vertices and colors
 * are copied a word at a time. Only the shaded packet repeats the color. */
typedef struct FlatFanTriangle {
    u32 tag;
    u32 color;
    u32 center;
    u32 edge_start;
    u32 edge_end;
} FlatFanTriangle;

typedef struct ShadedFanTriangle {
    u32 tag;
    u32 center_color;
    u32 center;
    u32 start_color;
    u32 edge_start;
    u32 end_color;
    u32 edge_end;
} ShadedFanTriangle;

void *build_elliptical_triangle_fan(SpriteColor *tint_a, SpriteColor *tint_b, struct POLY_FT4 *primitives,
                                    void *color_data, struct EllipseFanCommand *style, s32 *out_count, s32 shaded);

/* read_vram_blocks_to_buffer.c */
void read_vram_blocks_to_buffer(void);

/* refresh_vram_blocks_on_flag.c */
void refresh_vram_blocks_on_flag(void *sub_obj);

/* register_sprite_slot.c */
void register_sprite_slot(struct SpriteFrameState *entry, s32 index);

/* reset_callbacks_and_clear_vram.c */
void reset_callbacks_and_clear_vram(void);

/* reset_graphics_state.c */
void reset_graphics_state(void);

/* load_indexed_sprite_bundle.c */
void *load_indexed_sprite_bundle(s32 resource_id);

/* run_cd_image_commands.c */

/* run_image_load_commands.c */

/* transform_sprite_attachment_point.c */
void transform_sprite_attachment_point(struct SpriteFrameState *transform, SpriteAttachmentEntry *point, struct SVECTOR *result);

/* scale_four_points_about_center.c */
void copy_and_scale_screen_outline_points(void);

/* begin_transition_texture_read.c */
void begin_transition_texture_read(unsigned char *task_state);

/* init_orbit_motion_sprite.c */
struct ObjectNodeHeader;
struct Controller;
void init_orbit_motion_sprite(struct ObjectNodeHeader *object, struct Controller *owner);

/* load_scene_texture_and_data.c */
void load_scene_texture_and_data(s8 *status);

/* load_variant_texture_set.c */
void load_variant_texture_set(void);

/* set_gauge_color_ratio.c */
void set_gauge_color_ratio(struct CardDisplayNode *outputs, s32 numerator, s32 denominator);

/* set_color_components_and_scaled_fields_second.c */
void advance_gauge_ramp_and_decay(struct MenuSelectionBody *state, struct ObjectPosition *position, struct CardDisplayNode *gauge);

/* set_sprite_animation_frame.c */
void set_sprite_animation_frame(SpriteFrameState *obj, s16 frame_group, s16 frame_index, s32 slot_index);

/* sprite_projection.c */
s32 project_sprite_chain(void *group_data, struct ObjectPosition *position, struct SpriteFrameState *sprite, s32 unused);
void project_sprite_commands(void *context, struct ObjectPosition *position, struct SpriteFrameState *entry, s16 depth_bias);

/* update_tagged_record_flag.c */
void update_record_chain_status_bit(u8 *record, s32 set_status_bit);

/* update_vsync_frame_id.c */
s32 update_vsync_frame_id(s32 id_mode);

/* upload_dispatch_entry_vram_rows.c */
void upload_dispatch_entry_vram_rows(u16 entry_index);

/* upload_eligible_entries_by_mode.c */
void upload_eligible_entries_by_mode(struct SpritePartCommand *entries, void **shared_value);

/* upload_entry_textures.c */
void upload_entry_textures(struct S_80047694 *state);

/* upload_entry_textures_narrow.c */
void upload_entry_textures_narrow(struct SpritePartCommand *entries, void **source_record_ptr);

/* upload_entry_textures_wide.c */
void upload_entry_textures_wide(struct SpritePartCommand *entries, void **source_record_ptr);

/* upload_image_blocks.c */
void upload_tile_image_blocks(s32 image_addr, s32 tile_id, s32 num_blocks);

/* upload_three_color_gradient_palette.c */
void upload_three_color_gradient_palette(s32 palette_slot, u8 *rgb_start, u8 *rgb_mid, u8 *rgb_end, s32 blend_row, s32 semitrans_end);

/* upload_vram_entry_array.c */
void upload_vram_entry_array(struct DispatchVramRow *entries);

/* upload_vram_row_and_cache.c */
void upload_vram_row_and_cache(s32 src_addr, s32 vram_addr, s32 block_count, s32 skip_flags);

/* Data declarations. */
extern u16 cached_vsync_frame_id;
extern s16 image_block_upload_x;
extern s16 image_block_upload_y;
#include "engine/texture/packing_state.h"
extern s32 primitive_pair_primary_color;
extern s32 primitive_pair_secondary_color;
extern s32 sprite_command_depth_scale;

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void step_actor_animation(SpriteFrameState *entity, s32 slot_index);

struct CdCueEffectNode;
struct Controller;
void init_arc_motion_sprite(struct CdCueEffectNode *object, struct Controller *sub_object);

typedef struct {
    u8 f0;
    u8 f1;
    u8 f2;
    u8 f3;
    u16 f4;
    u16 f6;
    u8 f8;
    u8 f9;
    u8 f10;
    u8 f11;
} ShadedLineRenderTemplate;

extern ShadedLineRenderTemplate shaded_line_render_templates[16];

void run_image_load_commands(s32 data_base, void *scratch);

#endif
