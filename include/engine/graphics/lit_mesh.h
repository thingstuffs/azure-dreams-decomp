#ifndef ENGINE_GRAPHICS_LIT_MESH_H
#define ENGINE_GRAPHICS_LIT_MESH_H
#include "common.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/sprite_frame_state.h"
/* UNION: draw_map_cell_mesh and draw_shaded_map_tiles copy the whole face word to scratch and read its parts
 * there. draw_lit_mesh reads UV3, counts and flags directly from the face. The counts and flags together identify
 * the last face. The low four bits of group_counts count faces left with this normal, including this face. The high
 * four count faces to skip behind the group. Floor queries always skip them. Map renderers skip them after drawing
 * the group's last face. Flag bit 0 excludes the face from surface queries and blends it in both map renderers. In
 * draw_map_cell_mesh bit 1 keeps sides between cells sharing flag 0x80 and blocks the cell overlay. Bit 0 or
 * distance can still cause blending. Bit 6 means no ceilings precede the list. Bit 7 marks the last face. */
typedef union LitFaceControl {
    s32 word;
    struct {
        u16 uv3;
        u16 counts_flags;
    } halves;
    struct {
        u16 uv3;
        u8 group_counts;
        s8 flags;
    } parts;
} LitFaceControl;

/* LitFaceControl.parts.group_counts packs faces remaining below the number to skip. */
enum LitFaceGroupCount {
    LIT_FACE_GROUP_LAST = 1, /* Finish the normal group when only the current face remains */
    LIT_FACE_LAST_WITHOUT_SKIP = 1, /* Only this face remains and no faces follow behind the group */
};

/* Parts of LitFaceControl. */
enum LitFaceBits {
    LIT_FACE_BLEND = 0x01,
    /* Keep the face between see-through neighbors and exempt it from the see-through overlay */
    LIT_FACE_KEEP_WHEN_SEE_THROUGH = 2,
    LIT_GROUP_COUNT_MASK = 0x0F,
    LIT_FACES_BEHIND_MASK = 0xF0,
    LIT_FACES_BEHIND_SHIFT = 4
};

/* The face stream advances by 0x18, and each emitted quad by 0x28.
 * The scratch record names only the offsets observed by draw_lit_mesh.
 * UV words overlap the actual palette/page halfwords modified by the draw. */
typedef struct LitMeshFace {
    u16 vertex_indices[4];
    s32 uv_clut;
    s32 uv_page;
    /* UNION: draw_map_cell_mesh and draw_shaded_map_tiles copy this word of a face whole into their scratch
     * record; draw_lit_mesh reads the index and the texture coordinate alone from faces of the same lists.
     * build_visible_tile_quads reads the texture coordinate alone, select_containing_cell_surface the index alone. */
    union {
        s32 word;
        struct {
            u16 normal_index;
            u16 uv2;
        } halves;
    } normal_uv2;
    LitFaceControl uv3_flags;
} LitMeshFace;

/* FT4-sized cursor slot. The map renderer also reuses slots for flat quads and draw mode. */
typedef struct LitMeshQuadPacket {
    s32 tag;
    SpriteColor color;
    s32 xy0;
    PacketTexel uv_clut; /* Copy the face word and add the mesh palette offset to its CLUT half. */
    s32 xy1;
    PacketTexel uv_page; /* Copy the face word and replace the page blend bits if the mesh overrides them. */
    s32 xy2;
    u16 uv2;
    u8 pad_1E[2];
    s32 xy3;
    u16 uv3;
    u8 pad_26[2];
} LitMeshQuadPacket;

/* Scratchpad of the lit meshes and of the warp pieces. draw_lit_mesh composes view and model into composed_transform and
 * sets the GTE from it. The warp composes model and piece there, then the saved view with it back into transform. */
typedef struct LitMeshDrawScratch {
    u8 pad00[0x20];
    u32 *ordering_table;
    u8 pad24[0xC];
    VECTOR scale;
    VECTOR translation;
    MATRIX transform;
    RotatedCorner vertices[4];
    s32 depth_cue;
    s32 gte_flag;
    u8 pad98[0x28];
    s32 depth;
    u8 padC4[0xC];
    MATRIX composed_transform;
    u8 padF0[0x24];
    s32 clip;
} LitMeshDrawScratch;
#endif
