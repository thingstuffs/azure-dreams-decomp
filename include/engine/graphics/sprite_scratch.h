#ifndef ENGINE_GRAPHICS_SPRITE_SCRATCH_H
#define ENGINE_GRAPHICS_SPRITE_SCRATCH_H

#include "common.h"
#include "shared/vector.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics/sprite_packet.h"
#include "sdk/libgte_matrix.h"

/* The projection inputs receive XY as one word and Z as a short. */
typedef struct PackedQuadVertex {
    u32 xy;
    s16 z;
    u8 pad_06[2];
} PackedQuadVertex;

typedef UnsignedPair16 SpriteScratchScreenPoint;

/* A projected corner. */
typedef union SpriteLinkedCorner {
    s32 word; /* UNION: RotTransPers writes both halves at once; the ring and a facing test use the word, the quad builders read x and y */
    SpriteScratchScreenPoint point;
} SpriteLinkedCorner;

/* A corner as a GTE vector, with x and y also as one word.
 * UNION: update_rotating_effect_fade adds the three halfwords to a position; draw_transformed_sprite_parts moves x and y
 * into its packet as one word; build_elliptical_triangle_fan writes x and y and copies them as one word;
 * transform_shade_and_queue_model_quads copies x and y of a model's vertex as one word and gives RotAverage4 the vector;
 * render_three_by_three_terrain_grid clears x and y as one word and gives RotTransPers and RotAverageNclip4 the vectors. */
typedef union RotatedCorner {
    SVECTOR vector;
    PackedQuadVertex packed;
} RotatedCorner;

/* Quad renderers share these UV, matrix, vertex, depth and GTE output slots.
 * The three input words at +0x30 hold camera angles before they are reused
 * for scale. The matrix translation is also the temporary sprite offset.
 * Terrain surface queries use the scratchpad from +0x140. matrix_50 and matrix_D0 swap roles in
 * transform_mesh_and_append_draw_packets, set_effect_gte_matrix and draw_lit_mesh. */
typedef struct SpriteQuadScratch {
    /* 0x000 */ SVECTOR position; /* RotTransPers input: the sprite's world position; draw_sprite_parts reads vx/vy set by its callers */
    /* 0x008 */ s32 uv_u_start;
    /* 0x00C */ s32 uv_v_start;
    /* 0x010 */ s32 uv_u_extent; /* the width of the part in its texture; the start is added before the packet is filled: then the far U */
    /* 0x014 */ s32 uv_v_extent; /* the height, then the far V in the upper byte */
    /* 0x018 */ void *packet_cursor; /* draw-context packet cursor copied here for the walk */
    /* 0x01C */ u8 pad_1C[4];
    /* 0x020 */ u32 *ordering_table;
    /* 0x024 */ u16 sprite_flags;
    /* 0x026 */ u16 pad_26;
    /* 0x028 */ RotatedCorner rotation; /* The angles for RotMatrix, the normal of a tile for NormalColorCol, or a position for RotTransPers. */
    /* camera angles, then the ScaleMatrix scale; an attachment point then takes x and z for angles */
    /* 0x030 */ VECTOR input;
    /* 0x040 */ VECTOR translation;
    /* 0x050 */ MATRIX matrix_50; /* composed matrix set into the GTE in most renderers, and RotMatrix writes it directly in several */
    /* 0x070 */ SVECTOR vertices[4]; /* RotTransPers4/RotAverage4 inputs */
    /* 0x090 */ s32 depth_cue;
    /* 0x094 */ s32 gte_flag;
    /* 0x098 */ RotatedCorner rotated[4]; /* rotated corners of the rotating quads; projected parts in draw_transformed_sprite_parts; [0] holds RotMatrix angles in the sprite quad builders */
    /* 0x0B8 */ SpriteLinkedCorner screen_origin;
    /* 0x0BC */ u8 pad_BC[4];
    /* 0x0C0 */ s32 sort_depth;
    /* 0x0C4 */ s32 second_depth; /* second vertex depth in transform_mesh_and_append_draw_packets; depth base in render_three_by_three_terrain_grid */
    /* 0x0C8 */ s32 third_depth;
    /* 0x0CC */ s32 depth_offset;
    /* 0x0D0 */ MATRIX matrix_D0; /* RotMatrix output in most renderers; composed matrix set into the GTE in three */
    /* 0x0F0 */ SpriteLinkedCorner projected_vertices[4]; /* RotTransPers4 outputs */
    /* 0x100 */ SVECTOR angles; /* RotMatrix input */
    /* 0x108 */ u16 extent_x;
    /* 0x10A */ u16 extent_y;
    /* 0x10C */ u8 pad_10C[8];
    /* 0x114 */ s32 winding; /* NormalClip result of the projected quad */
    /* 0x118 */ struct SpritePartCommand *texture_entries; /* texture commands of the strip projector */
    /* 0x11C */ MATRIX view_matrix; /* ReadRotMatrix copy composed with the rotation */
    /* 0x13C */ u32 vertex_y_offset; /* set by the callers of project_sprite_commands before the call */
} SpriteQuadScratch;
#define SPRITE_SCRATCH ((SpriteQuadScratch *)0x1F800000)

/* The linked renderer's matrix: five packed rotation words followed by three translation words.
 * UNION: draw_linked_sprite_nodes copies the eight words one by one between the scratch and its nodes and composes the same
 * storage as a matrix; draw_sprites_with_dimmed_copies uses it as a matrix only. */
typedef union SpriteLinkedMatrix {
    struct {
        s32 rotation_row0_xy;
        s32 rotation_row0_z_row1_x;
        s32 rotation_row1_yz;
        s32 rotation_row2_xy;
        s32 rotation_row2_z_pad;
        s32 translation_x;
        s32 translation_y;
        s32 translation_z;
    } words;
    MATRIX transform;
} SpriteLinkedMatrix;

typedef struct SpriteLinkedScreenPoint {
    SpriteLinkedCorner corner;
    u32 pad;
} SpriteLinkedScreenPoint;

/* The linked renderer's scratch slots are displaced by four bytes from the
 * other quad renderers: vertices begin at +0x74 and projected XY at +0x9C. The town menu and map
 * quad builders and the ring builder use the same slots. */
typedef struct SpriteLinkedScratch {
    /* 0x000 */ u8 pad_000[4];
    /* 0x004 */ SVECTOR position;
    /* 0x00C */ s32 uv_u_start;
    /* 0x010 */ s32 uv_v_start;
    /* 0x014 */ s32 uv_u_extent; /* the width of the part in its texture; the start is added before the packet is filled: then the far U */
    /* 0x018 */ s32 uv_v_extent; /* the height, then the far V in the upper byte */
    /* 0x01C */ SpriteQuadPacket *packet_cursor; /* the next free packet of the frame while a chain is drawn */
    /* 0x020 */ u8 pad_020[4];
    /* 0x024 */ u32 *ordering_table;
    /* 0x028 */ u16 context_flags;
    /* 0x02A */ u8 pad_02A[2];
    /* 0x02C */ SVECTOR work_vector; /* RotMatrix angles in animate_spinning_shrinking_object; RotTransSV position in update_door_projection_sprite */
    /* 0x034 */ VECTOR scale; /* ScaleMatrix scale */
    /* 0x044 */ VECTOR translation;
    /* 0x054 */ SpriteLinkedMatrix matrix;
    /* 0x074 */ SVECTOR vertices[4]; /* RotTransPers4 inputs */
    /* 0x094 */ s32 depth_cue;
    /* 0x098 */ s32 gte_flag;
    /* 0x09C */ SpriteLinkedScreenPoint projected_vertices[4];
    /* 0x0BC */ SpriteLinkedCorner screen_origin;
    /* 0x0C0 */ u8 pad_0C0[4];
    /* 0x0C4 */ s32 ordering_depth;
    /* 0x0C8 */ MATRIX work_matrix;
    /* 0x0E8 */ SpriteLinkedCorner screen[4]; /* RotTransPers4 outputs of the menu and map builders; in the ring builder the inner and middle point of this step, then of the step before */
    /* 0x0F8 */ SVECTOR work_angles; /* RotMatrix angles for work_matrix in draw_sprites_with_dimmed_copies */
    /* 0x100 */ SVECTOR sprite_offset;
    /* 0x108 */ u8 pad_108[0xC];
    /* 0x114 */ SpriteColor ring_color; /* from here on only the town ring builder: this step and the step before */
    /* 0x118 */ SpriteColor previous_ring_color;
    /* 0x11C */ u8 pad_11C[8];
    /* 0x124 */ SpriteLinkedCorner outer;
    /* 0x128 */ SpriteLinkedCorner previous_outer;
} SpriteLinkedScratch;
#define LINKED_SPRITE_SCRATCH ((SpriteLinkedScratch *)0x1F800000)


/* RotTransPersN output arrays: screen points, depths, and one halfword array that receives both the
 * interpolation and flag outputs. */
typedef struct PointListScratch {
    /* 0x000 */ s32 screen_xy[64]; /* packed sxy words RotTransPersN writes; read as words */
    /* 0x100 */ s16 depths[64];
    /* 0x180 */ u16 gte_discard[64]; /* RotTransPersN p and flag arrays, both aimed here and never read */
} PointListScratch;
#define POINT_LIST_SCRATCH ((PointListScratch *)0x1F800000)

/* The renderers of textured sprite quads. */
enum SpriteQuadConstant {
    SPRITE_GEOM_OFFSET_X = 160, /* the GTE adds these to every projected point */
    SPRITE_GEOM_OFFSET_Y = 120,
    SPRITE_Z_PER_OTZ = 4,
    SPRITE_UV_COMPONENT_BITS = 8,
    SPRITE_UV_OVERFLOW_BIT = 1 << SPRITE_UV_COMPONENT_BITS,
    SPRITE_UV_LIMIT = 0x100 /* First coordinate past the texture page */
};

/* A projected corner counts as on screen up to 32 dots outside the 320 x 224 picture. */
#define SPRITE_ON_SCREEN(x, y) (((x) >= -0x20 && (x) <= 0x160) && ((y) >= -0x20 && (y) <= 0x100))

/* Turn a width or height into the last texel. Bit 8 triggers a single decrement, so an end of 257 becomes 256. */
static __inline__ void mesh_extent_to_last_texel(s32 *extent, s32 first)
{
    *extent += first - 1;
    if (*extent & SPRITE_UV_OVERFLOW_BIT) {
        (*extent)--;
    }
}

/* The upper half of the first shadow UV word carries the palette id. */
enum ShadowClutPacked {
    /* Select the shadow palette on row 510 when the texture page has its 8-bit flag set */
    SHADOW_CLUT_PACKED_WIDE = 0x7F800000,
    SHADOW_CLUT_PACKED = 0x7FC00000, /* Select the shadow palette at VRAM column zero on row 511 */
};

/* The sprite renderers adjust the far texture edge when its axis reaches the scale threshold. */
enum SpriteUvTrim {
    SPRITE_UV_TRIM_SCALE = 0x1800, /* From this axis scale on the last corner is drawn one texel shorter */
};

#endif
