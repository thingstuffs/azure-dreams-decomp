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
 * updates both representations before spawning the impact sprite. */
typedef struct TownMapEffectMotion {
    Fixed1616 x, y, z;
    Fixed1616 velocity_x, velocity_y, velocity_z;
} TownMapEffectMotion;

/* The falling object's 16.16 motion; the line callback reads the integer halves as unsigned shifts. */
typedef struct TownMapFallingMotion {
    TownMapEffectMotion fixed;
} TownMapFallingMotion;

typedef struct TownMapFallingObject {
    u8 pad_00[0xC];
    s16 tail_x;
    s16 tail_y;
    s16 tail_z;
    u8 pad_12[0xA];
    TownMapFallingMotion motion;
    u8 pad_34[0x14];
    s16 timer;
    u8 pad_4A[2];
    u16 state;
} TownMapFallingObject;

typedef struct TownMapSpawnState {
    u16 origin_x;
    u16 origin_y;
    u16 origin_z;
    u8 pad_06[2];
    s16 base_y;
    s16 span_y;
    s16 state;
    u16 count;
} TownMapSpawnState;

/* Body of the spawner that creates short-lived radial objects. */
typedef struct ShortLivedSpawnerObject {
    u8 pad_00[0x48];
    u16 timer;
    s16 count;
} ShortLivedSpawnerObject;

struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;


void update_falling_object(TownMapFallingObject *object);
void update_four_phase_animation(struct TownObjectRecord *object, ObjectPosition *context);

/* Callback entry points. */
void advance_building_animation_frame(BuildingSelectionHandlerBody *state);
void advance_building_texture_frame(BuildingSelectionHandlerBody *state);


extern u16 building_palette_frame_one[];
extern u16 building_palette_frame_two[];

extern u8 building_texture_phase_4[];
extern u8 building_texture_phase_8[];
extern u8 building_texture_phase_12[];
extern u8 building_palette_phase_2[];
extern u8 building_palette_phase_4[];
extern u8 building_palette_phase_6[];
extern SpriteSourceEntry yorozu_pose_return_sprite_source[];

#endif
