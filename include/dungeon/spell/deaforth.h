#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_SPELL_DEAFORTH_H
#define DUNGEON_SPELL_DEAFORTH_H
#include "common.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "dungeon/effect.h"
#include "dungeon/effect/spell_effect.h"

typedef struct TravelSpinBody {
    FacingTravelSpell *owner;
    u8 pad04[12];
    s16 elapsed_ticks;
    u8 pad12[2];
    s16 duration;
} TravelSpinBody;
/* Body of the seven-colour spark spawn_owner_random_variant_effect spawns for the reachable tile travel spell
 * (its update is update_seven_color_spark_effect): the spell whose child count the update raises each tick, the
 * spark's phase, the updates counted in the phase, its colour cycle tick, its drift duration and the spell's
 * target. */
typedef struct SevenColorSparkBody {
    FacingTravelSpell *owner;
    u8 pad_04[0xA];
    s16 phase;
    s16 elapsed_ticks;
    u16 color_tick;
    s16 duration;
    u8 pad_16[0x2];
    ActorRecord *target;
} SevenColorSparkBody;
/* Scratchpad slots of draw_indexed_shaded_quad: draw_two_radial_effect_bands leaves the four 16.16
 * corner positions of a band segment in positions; their integer halves become the RotAverage4
 * vertices, whose screen XY words land in screen before they are copied into the POLY_GT4. */
typedef struct RadialBandQuadScratch {
    /* 0x00 */ u32 *ordering_table;
    /* 0x04 */ u32 ot_index;
    /* 0x08 */ s32 depth_cue; /* RotAverage4 depth-cue output */
    /* 0x0C */ s32 gte_flag; /* RotAverage4 GTE flag output */
    /* 0x10 */ SVECTOR vertices[4];
    /* 0x30 */ VECTOR positions[4];
    /* 0x70 */ ScratchPair screen[4];
} RadialBandQuadScratch;
#define RADIAL_BAND_SCRATCH ((RadialBandQuadScratch *)0x1F800000)
/* The spark carries its spell and target into both callbacks of the radial bands. */
typedef struct RadialBandBody {
    FacingTravelSpell *owner;
    u8 pad_04[0x2];
    s16 frame;
    s16 color_tick;
    u16 duration;
    s16 tip_band_angle;
    s16 ring_band_angle;
    ActorRecord *target;
} RadialBandBody;
typedef struct ColoredOffsetSpriteBody {
    FacingTravelSpell *owner_context;
    u16 update_count;
    u16 state;
} ColoredOffsetSpriteBody;
void raise_counted_animated_sprite(ColoredOffsetSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite);
ObjectNodeHeader *create_colored_offset_sprite(FacingTravelSpell *owner, ObjectPosition *origin, s32 color,
                                               RadialBandBody *ignored_context);
void cycle_seven_color_fade(RadialBandBody *effect, ObjectPosition *position, struct SpriteFrameState *sprite);
s32 draw_indexed_shaded_quad(s16 texture_index, SpriteFrameState *sprite);
s32 draw_two_radial_effect_bands(RadialBandBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void create_randomized_radial_band_effect(SevenColorSparkBody *source, ObjectPosition *origin);
void update_seven_color_spark_effect(SevenColorSparkBody *obj, ObjectPosition *position, SpriteFrameState *sprite);
struct ObjectNodeHeader *spawn_owner_random_variant_effect(FacingTravelSpell *owner, ObjectPosition *transform);
void update_spinning_effect_motion(TravelSpinBody *particle, ObjectPosition *position, SpriteFrameState *sprite);
ObjectNodeHeader *spawn_owned_spinning_effect(FacingTravelSpell *owner, ObjectPosition *origin);
void update_deaforth_spell(FacingTravelSpell *body, ObjectPosition *position, SpriteFrameState *sprite);
#include "engine/graphics/sprite_animation.h"
extern u8 seven_color_sprite_data[];
#include "dungeon/effect/screen.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "dungeon/system.h"

/* The radial band triangles and quads sample these inclusive texture edges. */
enum BandTextureBounds {
    BAND_V_TOP = 64, /* Sample the first row of the band texture */
    BAND_V_BOTTOM = 127, /* Sample the last row of the band texture */
    BAND_U_LEFT = 192, /* Sample the left edge of the band texture */
    BAND_U_RIGHT = 255, /* Sample the last column of the band texture */
};

/* The radial band quad and triangle drawers sample the same texture page. */
enum MeshBandPage {
    MESH_BAND_PAGE_Y = 256, /* Use the radial band texture page at this VRAM Y coordinate */
    MESH_BAND_PAGE_X = 768, /* Use the radial band texture page at this VRAM X coordinate */
};

#endif
