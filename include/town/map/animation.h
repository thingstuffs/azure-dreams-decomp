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

/* The randomized spawner seeds the three anchor halves at +0C and the
 * integer halves of the embedded motion at +1C. The animation callback
 * updates both representations before spawning the impact sprite.
 * The falling object's 16.16 motion (an ObjectPosition); the line callback reads the integer halves as unsigned shifts. */
typedef struct TownMapFallingMotion {
    ObjectPosition fixed;
} TownMapFallingMotion;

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
    TownMapFallingMotion motion;
    u8 pad_34[0x14];
    s16 timer;
    u8 pad_4A[2];
    s16 state;
} TownMapFallingObject;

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

/* Body of the spawner of short-lived particles: each tick, for timer ticks, it makes count + 1 of them with its own
 * position and velocity, scattered at random in X and Y. */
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
void advance_building_animation_frame(BuildingSelectionHandlerBody *body);
void advance_building_texture_frame(BuildingSelectionHandlerBody *body);


extern u32 building_palette_frame_one[];
extern u32 building_palette_frame_two[];

extern u32 building_texture_phase_4[];
extern u32 building_texture_phase_8[];
extern u32 building_texture_phase_12[];
extern u32 building_palette_phase_2[];
extern u32 building_palette_phase_4[];
extern u32 building_palette_phase_6[];
extern SpriteSourceEntry yorozu_pose_return_sprite_source[];
void advance_actor_animation_pose(struct TownObjectRecord *actor, struct ObjectPosition *pose, SpriteFrameState *animation);
void create_spinning_mesh_and_sprite_group(struct TownObjectRecord *parent, ObjectPosition *position, SpriteFrameState *unused_sprite);

#endif
