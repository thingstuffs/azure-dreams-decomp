#ifndef SHARED_GAME_WORK_H
#define SHARED_GAME_WORK_H

#include "sdk/libgte_matrix.h"

struct ObjectNodeHeader;

/* ViewSlot: one of four 0x44-byte records at GameView+0xB4 (gameWork+0xCC/0x110/0x154/0x198).  One record type:
 * slus/w_8004D7A8 / w_8004D7E8 move whole records between slot 0 <-> 1 and 2 <-> 3 through func_8004D75C(dst, src);
 * slus/w_80040BB4 clears all four `callback` words.  `callback` (+0x00): code2 func_8004D0C8 / func_8004D110 store a
 * function there together with the record's data (+0x24 / +0x04); w_8004D294 hands &slot[0].unk_04 (position) and
 * &slot[2].unk_04 (rotation) to func_8004D1EC as transition targets.  Field widths are slot 0's retail accesses
 * (slots 1..3 are reached only at +0x00).  Other fields stay unk_. */
/* Embedded camera callback work: slots 0/2 run position/rotation, slots 1/3 hold queued records.
 * move_view_record transfers all 0x44 bytes and clears the source callback; no separate allocation. */
typedef struct ViewSlot {
    /* 0x000 */ void * callback; /* active view callback, called with the address of unk_04; null when idle */
    /* 0x004 */ void * unk_04; /* callback-specific data; interpolation stores the destination vector pointer here, with deltas in the following bytes */
    /* 0x008 */ unsigned char pad_08[0x8];
    /* 0x010 */ int unk_10; /* packed target X/Y halfwords in three-component interpolation mode */
    /* 0x014 */ int unk_14; /* target Z halfword at +0x14 in three-component interpolation mode */
    /* 0x018 */ int unk_18; /* three-component interpolation progress, initialized to 0; callback clamps completion at 0x1000 */
    /* 0x01C */ int interpolation_step; /* interpolation step: 0x400 / duration when nonzero, otherwise 0x1000; duration is not a direct frame count */
    /* 0x020 */ unsigned char pad_20[0x4];
    /* 0x024 */ void * position_source; /* position source read at +2/+6/+0xA by copy_camera_position_from_object */
    /* 0x028 */ short transition_frames_left;
    /* 0x02A */ short target_view_offset_z;
    /* 0x02C */ int unk_2C;
    /* 0x030 */ unsigned char pad_30[0x8];
    /* 0x038 */ struct ObjectNodeHeader *tracked_node; /* node followed by target tracking */
    /* 0x03C */ unsigned char pad_3C[0x8];
} ViewSlot;

/* GameView: g_game_work+0x018..0x1DB (0x1C4 bytes). It is a real sub-object: the original keeps its address
 * in a register across calls and passes it to display_formatted_context_message and get_entity_effect_value,
 * and flat fields of the work block do not match.
 * "View": 0x094..0x0B3 are four x,y,z,pad short vectors (8 bytes each; sync_saved_view_vectors copies them as
 * 8-byte aggregates into D_80083CE8, SavedViewVectors in shared/saved_view_vectors.h), from which
 * compose_and_install_camera_transform builds the GTE view transform (RotMatrix of 0x09C and 0x0AC, RotTrans
 * of 0x094 and of -0x0A4..0x0A8, CompMatrix, SetRotMatrix and SetTransMatrix). set_camera_targets sets the
 * position (0x0A4) and rotation (0x0AC, 12-bit angles) targets through the slots, and copy_camera_rotation
 * loads 0x0A4..0x0A8 from the integer x/y/z of D_80083780.
 * viewAngle (0x0B0, the z of vector 3, g_game_work+0xC8) is only read by the C: `(viewAngle + obj->angle +
 * 0x100) >> 9 & 7` picks an object's 8-way directional sprite (0x1000 = one turn). 0x090..0x092 are three
 * bytes read as an r, g, b triple into primitives and faded in or out by +-2 or 4. */
/* Camera/projection/lighting work embedded in resident GameWork, reused across scene setup.
 * init_dungeon_view sets render defaults; reset_camera_transition_fields clears transitions and binds the position source. */
typedef struct GameView {
    /* 0x000 */ short clip_x; /* horizontal origin of the render clipping rectangle, in screen coordinates */
    /* 0x002 */ short clip_y; /* vertical origin of the render clipping rectangle, in screen coordinates */
    /* 0x004 */ short clip_width; /* horizontal extent of the render clipping rectangle */
    /* 0x006 */ short clip_height; /* vertical extent of the render clipping rectangle */
    /* 0x008 */ SVECTOR outline[6]; /* Four corners, a copy of corner 0, and the transformed camera origin. */
    /* 0x038 */ MATRIX light_matrix; /* Psy-Q 3x3 light matrix plus translation words, passed to SetLightMatrix */
    /* 0x058 */ MATRIX color_matrix; /* Psy-Q 3x3 color matrix plus translation words, passed to SetColorMatrix */
    /* 0x078 */ int far_color_r;
    /* 0x07C */ int far_color_g;
    /* 0x080 */ int far_color_b;
    /* 0x084 */ int fog_far; /* far depth-cue parameter; dungeon initialization sets 0x1000 */
    /* 0x088 */ int projection_distance; /* GTE projection distance; dungeon initialization sets 0x200 */
    /* 0x08C */ short unk_08C;
    /* 0x08E */ unsigned char pad_08E[0x2];
    /* UNION: initialize_floor_generation_state stores the whole tint word of g_game_work.view, and
     * advance_paired_object_sequence reads and steps its red byte (parts.tint_r) on the same view while
     * writing the other bytes through the address of the word. */
    /* 0x090 */ union {
        unsigned int word;
        struct {
            unsigned char tint_r; /* view red modulation byte; gray-level updates use 0, 0x40 or 0x80 */
            unsigned char tint_g; /* view green modulation byte; gray-level updates use 0, 0x40 or 0x80 */
            unsigned char tint_b; /* view blue modulation byte; gray-level updates use 0, 0x40 or 0x80 */
            unsigned char unk_93;
        } parts;
    } tint;
    /* UNION: reset_camera_transition_fields stores both words of g_game_work.view.view_offset from the
     * default pair and update_current_and_saved_coordinates compares the first word with a saved coordinate
     * pair, while initialize_random_effect_position stores the z halfword (parts.view_offset_z) of the same
     * view and update_current_and_saved_coordinates reads the three halfwords one by one. */
    /* 0x094 */ union {
        unsigned int words[2];
        struct {
            short view_offset_x; /* X view-translation offset component, composed with the camera transform */
            short view_offset_y; /* Y view-translation offset component, composed with the camera transform */
            short view_offset_z; /* Z view-translation offset component, composed with the camera transform */
            unsigned char pad_09A[0x2];
        } parts;
    } view_offset;
    /* 0x09C */ struct {
        short view_rotation_offset_x; /* X rotation offset composed with the camera rotation */
        short view_rotation_offset_y; /* Y rotation offset composed with the camera rotation */
        short view_rotation_offset_z; /* Z rotation offset composed with the camera rotation */
        unsigned char pad_0A2[0x2];
    } view_rotation_offset;
    /* 0x0A4 */ struct {
        short camera_position_x; /* camera X target component, in integer world units */
        short camera_position_y; /* camera Y target component, in integer world units */
        short camera_position_z; /* camera height target component, in integer world units */
        unsigned char pad_0AA[0x2];
    } camera_position;
    /* UNION: reset_camera_transition_fields stores both words of g_game_work.view.camera_rotation from the
     * default pair, and set_camera_targets stores the three angle halfwords (parts) of the same view one by
     * one; project_vector_by_view_angle reads the view angle halfword. */
    /* 0x0AC */ union {
        unsigned int words[2];
        struct {
            short camera_rotation_x; /* camera X rotation; 0x1000 units per turn */
            short camera_rotation_y; /* camera Y rotation; 0x1000 units per turn */
            short viewAngle; /* camera azimuth used for eight-way sprite selection; 0x1000 units per turn */
            unsigned char pad_0B2[0x2];
        } parts;
    } camera_rotation;
    /* 0x0B4 */ ViewSlot slot[4]; /* position active/queued pair [0,1] and rotation active/queued pair [2,3]; runner restores queued work when active is idle */
} GameView;

/* MapGrid vertices pack the signed X and Y coordinates into the low and high halves. */
typedef struct MapVertex {
    int xy;
    unsigned short z;
    unsigned short pad_06;
} MapVertex;

/* MapGrid: g_game_work+0x1DC..0x1FB (0x20 bytes), the cell grid of the current map. It is a real sub-object
 * like `view`: the original forms its address as a base in dungeon, town and SLUS code. load_dungeon_layout
 * sets shiftX and shiftY from the map data, maskX = (1 << shiftX) - 1 and spanX = 64 << shiftX (the same for
 * y). Cells are 6 bytes and cell (x, y) is cells + (x + (y << shiftX)) * 6;
 * count_unblocked_cells_in_generation_region counts free cells (the cell's flags word is at +4).
 * is_map_coordinate_out_of_bounds checks x < 1 << shiftX and y < 1 << shiftY. World coordinates are 64 units
 * per cell (EntityRec: tile * 64 + 32), so span is the map size in world units. */
/* Current map descriptor embedded in GameWork; scene setup binds its borrowed cell/geometry data.
 * Width/height shifts give cell bounds; cells span 64 world units and use a six-byte stride. */
typedef struct MapGrid {
    /* 0x00 */ void * cells; /* borrowed six-byte map cells; index = x + (y << shiftX), flag halfword at byte +4 (see dungeon/level/tile_flags.h) */
    /* 0x04 */ void **cell_faces; /* relocated face-list pointers in packed geometry, indexed by cell ID; each user reads its own face record type */
    /* 0x08 */ void * vertices; /* map vertex table used for surface-height queries */
    /* 0x0C */ void * surface_planes; /* surface-normal vectors indexed by map faces */
    /* 0x10 */ unsigned char *tile_kind_flags; /* map resource bytes indexed by tile kind in apply_tile_flags_to_rectangle */
    /* 0x14 */ short shiftX; /* log2 of the map width in cells; also the row-stride shift */
    /* 0x16 */ short shiftY; /* log2 of the map height in cells */
    /* 0x18 */ short maskX; /* map column mask, (1 << shiftX) - 1 */
    /* 0x1A */ short maskY; /* map row mask, (1 << shiftY) - 1 */
    /* 0x1C */ short spanX; /* map width in world units, 64 << shiftX */
    /* 0x1E */ short spanY; /* map height in world units, 64 << shiftY */
} MapGrid;

/* g_game_work: the global work block, used by every program. It is one object: code reaches offsets
 * 0x000..0x1FC from one base address. Field widths and signs follow the accesses (a halfword only read
 * unsigned is unsigned; fields only stored default to signed). Fields stay unk_ until their meaning is known.
 * 0x000 is the draw context pointer (project_sprite_chain follows it to +0x8D0). 0x008, 0x00C and 0x010 are
 * the held, previous and newly pressed controller words. 0x018..0x1DB is `view` (GameView above).
 * 0x1DC..0x1FB is `map` (MapGrid above). 0x1FC is randSeed.
 * A few uses access a field wider or narrower than declared, through a view at the use: 0x004 as bytes, 0x008
 * as a halfword, view.0x090 as a word over three bytes, view.0x094/0x098/0x0AC/0x0B0 as a word copy. The size
 * is at least 0x200. */
/* Resident singleton shared by overlays; scene setup rebinds its draw/map pointers and embedded view.
 * Controller polling replaces input samples, frame rendering selects the current draw context. */
typedef struct GameWork {
    /* 0x000 */ struct GpuContext *draw_buffer; /* current frame draw context, one of the two that frame setup swaps (shared/gpu_packets.h) */
    /* 0x004 */ unsigned short frame_counter; /* texture-pack generation token; narrow/wide VRAM packers reset their cursors when their cached token differs */
    /* 0x006 */ unsigned char pad_006[0x2];
    /* 0x008 */ int buttons; /* currently held controller buttons, in the PS1 pad bit layout */
    /* 0x00C */ int previous_buttons; /* previous held-button sample saved before polling the controller */
    /* 0x010 */ int pressed_buttons; /* newly pressed controller bits, (buttons ^ previous_buttons) & buttons */
    /* 0x014 */ unsigned char pad_014[0x4];
    /* 0x018 */ GameView view; /* camera, lighting, clipping and view-transition state */
    /* 0x1DC */ MapGrid map; /* current map cell grid and geometry tables */
    /* 0x1FC */ int randSeed; /* dungeon random-generator state, stepped by seed * 0x41C64E6D + 0x3039 */
    /* 0x200 */ unsigned char pad_200[0x0];
} GameWork;

extern GameWork g_game_work;
extern MapGrid scene_geometry; /* g_game_work.map, reached by its own address */

/* Which of the eight directions the camera sees for something that faces `facing` (0x1000 is a full turn). */
#define VIEW_DIRECTION(facing) (((g_game_work.view.camera_rotation.parts.viewAngle + (facing) + 0x100) >> 9) & 7)

#endif
