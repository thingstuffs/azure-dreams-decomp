#ifndef ENGINE_GRAPHICS_LIT_MESH_H
#define ENGINE_GRAPHICS_LIT_MESH_H
#include "common.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/sprite_frame_state.h"
/* UNION: render_map_cell_mesh and render_shaded_map_tiles copy this word of a face whole into their scratch records and
 * read its parts there; draw_lit_mesh reads the coordinate, the counts and the flags alone from the face. The last face
 * is found by counts and flags together.
 * group_counts: low four bits, the faces left in the group of one normal, this one included; high four bits, the faces to
 * pass over behind the group: the floor queries always do, the map renderers when they drew its last face.
 * flags: bit 0, the surface queries pass over such a face and the map renderers draw it semi-transparent; bit 1, in
 * render_map_cell_mesh the face is drawn also towards a neighbor that shares cell flag 0x80, and never see-through;
 * bit 6, no ceiling faces stand before the list; bit 7, last face. */
typedef union LitFaceControl {
    s32 word;
    struct { u16 uv3; u16 counts_flags; } halves;
    struct { u16 uv3; u8 group_counts; s8 flags; } parts;
} LitFaceControl;

/* Parts of LitFaceControl. */
enum LitFaceBits {
    LIT_FACE_BLEND = 0x01, /* flags: blended when drawn, passed over by the surface queries */
    LIT_GROUP_COUNT_MASK = 0x0F, /* group_counts: the faces left in the group */
    LIT_FACES_BEHIND_MASK = 0xF0, /* and those to pass over behind it */
    LIT_FACES_BEHIND_SHIFT = 4
};

/* The face stream advances by 0x18, and each emitted quad by 0x28.
 * The scratch record names only the offsets observed by draw_lit_mesh.
 * UV words overlap the actual palette/page halfwords modified by the draw. */
typedef struct LitMeshFace {
    u16 vertex_indices[4];
    s32 uv_clut;
    s32 uv_page;
    /* UNION: render_map_cell_mesh and render_shaded_map_tiles copy this word of a face whole into their scratch
     * record; draw_lit_mesh reads the index and the texture coordinate alone from faces of the same lists.
     * build_visible_tile_quads reads the texture coordinate alone, select_containing_cell_surface the index alone. */
    union { s32 word; struct { u16 normal_index; u16 uv2; } halves; } normal_uv2;
    LitFaceControl uv3_flags;
} LitMeshFace;

/* FT4-sized cursor slot. The map renderer also reuses slots for flat quads and draw mode. */
typedef struct LitMeshQuadPacket {
    s32 tag;
    SpriteColor color;
    s32 xy0;
    PacketTexel uv_clut; /* draw_lit_mesh copies the face's word, then adds the texture to the clut half */
    s32 xy1;
    PacketTexel uv_page; /* the face's word, then the blend bits of the page half are replaced */
    s32 xy2;
    u16 uv2;
    u8 pad_1E[2];
    s32 xy3;
    u16 uv3;
    u8 pad_26[2];
} LitMeshQuadPacket;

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
    u32 depth;
    u8 padC4[0xC];
    MATRIX view_transform;
    u8 padF0[0x24];
    s32 clip;
} LitMeshDrawScratch;
#endif
