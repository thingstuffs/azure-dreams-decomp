#ifndef TOWN_MAP_ANIMATION_H
#define TOWN_MAP_ANIMATION_H

#include "common.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/dungeon_delay_views.h"
#include "shared/sprite_source.h"

/* VRAM rectangle the building texture and palette uploads fill and pass to LoadImage and StoreImage. */
extern RECT building_upload_rect;

typedef struct BuildingSelectionHandlerBody {
    /* 0x00 */ s16 animation_tick;
    /* 0x02 */ s16 selection_kind;
} BuildingSelectionHandlerBody;

/* TownMapFallingObject.state */
enum TownFallingStreakState {
    TOWN_STREAK_BEGIN = 0,
    TOWN_STREAK_GROW = 1, /* the head falls, the tail stays */
    TOWN_STREAK_FALL = 2,
    TOWN_STREAK_LAND = 3, /* the head has landed; the tail follows for four more updates and stays above the ground */
    TOWN_STREAK_END = 0xFF,
};

typedef struct TownMapFallingObject {
    u8 pad_00[0xC];
    SVECTOR tail; /* the upper end of the streak */
    u8 pad_14[8];
    ObjectPosition motion;
    u8 pad_34[0x14];
    s16 timer;
    u8 pad_4A[2];
    s16 state;
} TownMapFallingObject;

enum TownRainPhase {
    TOWN_RAIN_STEADY = 0,
    TOWN_RAIN_TAPER = 1,
};

typedef struct TownMapSpawnState {
    u16 origin_x;
    u16 origin_y;
    u16 origin_z;
    u8 pad_06[2];
    s16 base_y;
    s16 span_y;
    s16 state;
    u16 rain_intensity;
} TownMapSpawnState;

/* Each update tries to spawn attempts_minus_one + 1 particles with the spawner's motion and random X and Y offsets.
 * The spawner retires when its timer runs out. */
typedef struct ShortLivedSpawnerObject {
    /* PAD: Bytes 0x00-0x47 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal, made by a direct call. */
    u8 pad_00[0x48];
    s16 timer;
    s16 attempts_minus_one;
} ShortLivedSpawnerObject;

struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;

void update_falling_object(TownMapFallingObject *object);
void update_four_phase_animation(struct TownObjectRecord *object, ObjectPosition *position);

/* Callback entry points. */
void update_building_animation_frame(BuildingSelectionHandlerBody *body);
void update_building_texture_frame(BuildingSelectionHandlerBody *body);

extern u32 building_palette_frame_one[];
extern u32 building_palette_frame_two[];

extern u32 building_texture_phase_4[];
extern u32 building_texture_phase_8[];
extern u32 building_texture_phase_12[];
extern u32 building_palette_phase_2[];
extern u32 building_palette_phase_4[];
extern u32 building_palette_phase_6[];
extern SpriteSourceEntry yorozu_pose_return_sprite_source[];
void update_actor_animation_pose(struct TownObjectRecord *actor, struct ObjectPosition *position,
                                 SpriteFrameState *sprite);
void create_spinning_mesh_and_sprite_group(struct TownObjectRecord *parent, ObjectPosition *position,
                                           SpriteFrameState *unused_sprite);

/* Dimensions of building_upload_rect for texture and palette transfers. */
enum BuildingUploadSize {
    BUILDING_FRAME_WORDS = 8, /* Transfer eight VRAM words per row of a frame or its saved strip */
    BUILDING_CLUT_COLORS = 16, /* Upload one row of colors for a single palette frame */
    BUILDING_FRAME_ROWS = 32, /* Upload one texture frame from a vertical strip */
    BUILDING_CYCLE_COLORS = 0x40, /* Save four adjacent palettes from the cycling color row */
    BUILDING_STRIP_ROWS = 128, /* Save the four texture frames stacked vertically */
};

#endif
