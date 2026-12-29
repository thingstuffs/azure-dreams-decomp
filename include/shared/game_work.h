#ifndef SHARED_GAME_WORK_H
#define SHARED_GAME_WORK_H

#include "sdk/libgte_matrix.h"
#include "shared/pad_state.h"
#include "engine/camera/interpolation.h"

struct ObjectNodeHeader;

/* Embedded camera callback work: slots 0/2 run position/rotation, slots 1/3 hold queued records.
 * move_view_record transfers all 0x44 bytes and clears the source callback; no separate allocation. */
/* Work words of the view callbacks that follow a target or copy a position. */
typedef struct ViewSlotWork {
    /* 0x000 */ Vec3s *vector; /* vector of the callback: the view vector it writes, the target coordinates that follow, or the source copy_view_source_position reads */
    /* 0x004 */ Vec3s target_point; /* coordinates of the target; z is the terrain height under it when the callback samples the terrain */
    /* 0x00A */ unsigned char pad_0A[0x2];
    /* 0x00C */ struct ObjectPosition *target; /* position of the tracked object */
    /* 0x010 */ int depth_offset; /* opening approach: extra view distance, reduced by a quarter each frame */
    /* 0x014 */ int mode; /* 1 for the opening approach; 9, 0xC or 0xD, set by the three tracking setters */
    /* 0x018 */ int phase; /* opening approach: 0 moves in, 1 hands over to target tracking; the tracking setters clear it */
    /* 0x01C */ unsigned char pad_1C[0x4];
    /* 0x020 */ struct ObjectPosition *position_source; /* position source read at +2/+6/+0xA by copy_camera_position_from_object */
    /* 0x024 */ short transition_frames_left; /* frames left in the camera transition: it moves the vertical view offset, in the opening approach also position and angles; tracking lets it run down to -0x80 */
    /* 0x026 */ short target_view_offset_z;
    /* 0x028 */ int unk_28; /* cleared by the tracking setters */
    /* 0x02C */ unsigned char pad_2C[0x8];
    /* 0x034 */ struct ObjectNodeHeader *tracked_node; /* node followed by target tracking; cleared when it is removed */
    /* 0x038 */ unsigned char pad_38[0x8];
} ViewSlotWork;

/* Values of ViewSlotWork.phase. */
enum ViewApproachPhase {
    /* Tracking setup clears the phase, and the opening camera moves in before following the player */
    VIEW_MOVE_IN = 0,
    VIEW_START_FOLLOWING = 1, /* Start following the player and release the pending camera action */
};

/* Values of ViewSlotWork.mode. */
enum ViewTrackingMode {
    /* Approach the target from a random point over 64 frames, then switch to player tracking */
    VIEW_OPENING_APPROACH = 1,
    /* Follow a nearby target using terrain height and save its last position if its node is removed */
    VIEW_FOLLOW_TARGET = 9,
    /* The camera eases toward the moving Leograve spell while adjusting its view offset */
    VIEW_FOLLOW_LEOGRAVE = 0xC,
    VIEW_FOLLOW_SNOW_SHOOT = 0xD, /* The camera follows the leading Snow Shoot projectile as it moves */
};

typedef struct ViewSlot {
    /* 0x000 */ void (*callback)(ViewSlotWork *work); /* active view callback; null when idle */
    /* UNION: the callback of the slot says which record the words hold: advance_camera_interpolation, installed by
     * initialize_three_component_interpolation, steps interpolation (it finds the slot from the work it gets);
     * every other callback works on tracking.
     * The tracking setters compare the old target and mode whatever the callback was. */
    /* 0x004 */ union {
        ViewSlotWork tracking;
        CameraInterpolationBody interpolation;
    } work;
} ViewSlot;

/* GameView.outline stores the projected corners, the closing point and the transformed camera origin. */
enum ViewOutlineSize {
    VIEW_OUTLINE_POINTS = 6, /* Reserve four corners, a repeat of the first corner and the camera origin */
};

/* GameView: g_game_work+0x018..0x1DB (0x1C4 bytes). It is a sub-object of the work block. "View": 0x094..0x0B3 are four
 * x,y,z,pad short vectors (8 bytes each; sync_saved_view_vectors copies them as 8-byte aggregates into
 * saved_view_vectors, SavedViewVectors in shared/saved_view_vectors.h), from which compose_and_install_camera_transform
 * builds the GTE view transform (RotMatrix of 0x09C and 0x0AC, RotTrans of 0x094 and of -0x0A4..0x0A8, CompMatrix,
 * SetRotMatrix and SetTransMatrix). set_camera_targets sets the position (0x0A4) and rotation (0x0AC, 12-bit angles)
 * targets through the slots, and move_camera_to_reference_entity loads 0x0A4..0x0A8 from the integer x/y/z of
 * view_reference_entity. viewAngle (0x0B0, the z of vector 3, g_game_work+0xC8) is the camera azimuth, written by
 * set_camera_targets and by scenes and effects that turn the camera: `(viewAngle + obj->angle +
 * 0x100) >> 9 & 7` picks an object's 8-way directional sprite (0x1000 = one turn). 0x090..0x092 are three bytes read as
 * an r, g, b triple into primitives and faded in or out by +-2 or 4. */
/* Camera/projection/lighting work embedded in resident GameWork, reused across scene setup.
 * init_dungeon_view sets render defaults; reset_camera_to_default_view clears transitions and binds the position source. */
typedef struct GameView {
    /* 0x000 */ short clip_x; /* horizontal origin of the render clipping rectangle, in screen coordinates */
    /* 0x002 */ short clip_y; /* vertical origin of the render clipping rectangle, in screen coordinates */
    /* 0x004 */ short clip_width; /* horizontal extent of the render clipping rectangle */
    /* 0x006 */ short clip_height; /* vertical extent of the render clipping rectangle */
    /* 0x008 */ SVECTOR outline[VIEW_OUTLINE_POINTS]; /* Four corners, a copy of corner 0, and the transformed camera origin. */
    /* 0x038 */ MATRIX light_matrix; /* Psy-Q 3x3 light matrix plus translation words, passed to SetLightMatrix */
    /* 0x058 */ MATRIX color_matrix; /* Psy-Q 3x3 color matrix plus translation words, passed to SetColorMatrix */
    /* 0x078 */ int far_color_r;
    /* 0x07C */ int far_color_g;
    /* 0x080 */ int far_color_b;
    /* 0x084 */ int fog_far; /* far depth-cue parameter; dungeon initialization sets 0x1000 */
    /* 0x088 */ int projection_distance; /* GTE projection distance; dungeon initialization sets 0x200 */
    /* 0x08C */ short unk_08C;
    /* 0x08E */ unsigned char pad_08E[0x2];
    /* UNION: initialize_map_and_build_dungeon_floor stores the whole tint word of g_game_work.view, and
     * update_player_familiar_fusion steps its red byte (parts.r) and copies it to the green and
     * blue bytes. */
    /* 0x090 */ union ViewTint {
        unsigned int word;
        CVECTOR parts; /* modulation of the view by channel; gray-level updates use 0, 0x40 or 0x80 */
    } tint;
    /* UNION: reset_camera_to_default_view stores both words of g_game_work.view.view_offset from the default pair
     * and update_current_and_saved_coordinates compares the first word with the current pair of its state, while
     * start_camera_approach_from_random_angle stores the z halfword (parts.vz) of the same view and
     * update_current_and_saved_coordinates reads the three halfwords one by one. */
    /* 0x094 */ union {
        unsigned int words[2];
        SVECTOR parts; /* view translation composed with the camera transform */
    } view_offset;
    /* 0x09C */ SVECTOR view_rotation_offset; /* rotation composed with the camera rotation */
    /* 0x0A4 */ SVECTOR camera_position; /* camera target, in integer world units; vz is the height */
    /* UNION: reset_camera_to_default_view stores both words of g_game_work.view.camera_rotation from the
     * default pair, and set_camera_targets stores the three angle halfwords (parts) of the same view one by
     * one; project_vector_by_view_angle reads the view angle halfword. sync_saved_view_vectors copies the
     * whole vector into the saved view. */
    /* 0x0AC */ union {
        unsigned int words[2];
        struct {
            short camera_rotation_x; /* camera X rotation; 0x1000 units per turn */
            short camera_rotation_y; /* camera Y rotation; 0x1000 units per turn */
            short viewAngle; /* camera azimuth used for eight-way sprite selection; 0x1000 units per turn */
            unsigned char pad_0B2[0x2];
        } parts;
        SVECTOR vector;
    } camera_rotation;
    /* 0x0B4 */ ViewSlot slot[4]; /* position active/queued pair [0,1] and rotation active/queued pair [2,3]; runner restores queued work when active is idle */
} GameView;

/* GameView.slot: the active slot of each pair; the queued one stands behind it. */
enum ViewSlotIndex {
    VIEW_SLOT_POSITION = 0, /* The active camera position */
    VIEW_SLOT_POSITION_QUEUED = 1, /* The camera position that waits until the active one is idle */
    VIEW_SLOT_ROTATION = 2, /* The active camera rotation */
    VIEW_SLOT_ROTATION_QUEUED = 3, /* The camera rotation that waits until the active one is idle */
};

/* One corner of the map geometry (MapGrid.vertices).
 * UNION: the renderers and the height queries copy x and y as one word; the queries and the terrain preview also read them
 * alone. */
typedef struct MapVertex {
    union { int word; struct { short x, y; } parts; } xy;
    short z;
    short pad_06;
} MapVertex;

/* MapGrid: g_game_work+0x1DC..0x1FB (0x20 bytes), the cell grid of the current map. It is a real sub-object
 * like `view`: the original forms its address as a base in dungeon, town and SLUS code. load_dungeon_layout
 * sets shiftX and shiftY from the map data, maskX = (1 << shiftX) - 1 and spanX = 64 << shiftX (the same for
 * y). Cell (x, y) has the index x + (y << shiftX); dungeon cells are 6 bytes, the town reads its cells as halfwords;
 * count_unblocked_cells_in_generation_region counts free cells (the cell's flags word is at +4).
 * is_map_coordinate_out_of_bounds checks x < 1 << shiftX and y < 1 << shiftY. World coordinates are 64 units
 * per cell (ObjectPosition: tile * 64 + 32), so span is the map size in world units. */
/* Current map descriptor embedded in GameWork; scene setup binds its borrowed cell/geometry data.
 * Width/height shifts give cell bounds; cells span 64 world units; a cell takes six bytes
 * in the dungeon and two in town. */
typedef struct MapGrid {
    /* 0x00 */ void * cells; /* borrowed map cells, index = x + (y << shiftX): six bytes each in the dungeon, flag halfword at byte +4 (see dungeon/level/tile_flags.h), a halfword each in town */
    /* 0x04 */ struct LitMeshFace **cell_faces; /* relocated face-list pointers in packed geometry, indexed by cell ID */
    /* 0x08 */ MapVertex *vertices; /* corners of the map faces, for the renderers and the surface-height queries */
    /* 0x0C */ SVECTOR *surface_planes; /* normals of the map faces, 4096 to the unit; LitMeshFace.normal_uv2 holds the index */
    /* 0x10 */ unsigned char *tile_kind_flags; /* map resource bytes indexed by tile kind in apply_tile_flags_to_rectangle */
    /* 0x14 */ short shiftX; /* log2 of the map width in cells; also the row-stride shift */
    /* 0x16 */ short shiftY; /* log2 of the map height in cells */
    /* 0x18 */ short maskX; /* map column mask, (1 << shiftX) - 1 */
    /* 0x1A */ short maskY; /* map row mask, (1 << shiftY) - 1 */
    /* 0x1C */ short spanX; /* map width in world units: 0x180 from dungeon setup, 64 << shiftX from load_dungeon_layout */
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
    /* 0x008 */ ControllerButtonHistory controller; /* held, previous, and newly pressed buttons */
    /* 0x014 */ unsigned char pad_014[0x4];
    /* 0x018 */ GameView view; /* camera, lighting, clipping and view-transition state */
    /* 0x1DC */ MapGrid map; /* current map cell grid and geometry tables */
    /* 0x1FC */ unsigned int randSeed; /* dungeon random-generator state, stepped by seed * 0x41C64E6D + 0x3039 */
    /* 0x200 */ unsigned char pad_200[0x0];
} GameWork;

extern GameWork g_game_work;
extern MapGrid scene_geometry; /* g_game_work.map, reached by its own address */

#include "shared/direction.h"

/* Tracking routines return change_flags describing the previous ViewSlotWork target and mode. */
enum ViewChangeFlags {
    VIEW_TARGET_CHANGED = 1, /* The target pointer changed, so restart the camera transition timer */
    /* The previous mode differed from VIEW_FOLLOW_TARGET regardless of the new mode */
    VIEW_WAS_NOT_FOLLOW_TARGET = 2,
};

/* Town MapGrid axes share the same tile count, wrapping and world span. */
enum TownGridLayout {
    TOWN_GRID_SHIFT = 7, /* The map of the town is 128 tiles wide and high */
    TOWN_GRID_MASK = 0x7F, /* Wrap either tile coordinate into the town grid */
    TOWN_GRID_SIDE = 128, /* Clear every tile along each axis of the square grid */
    TOWN_GRID_SPAN = 0x2000, /* Cover 128 tiles of 64 world units along each axis */
};

#endif
