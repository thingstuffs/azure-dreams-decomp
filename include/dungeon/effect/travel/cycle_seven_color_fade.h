#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_OVL_18D6800_H
#define DUNGEON_OVL_18D6800_H
#include "common.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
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
#include "modules/dungeon_native_abi.h"
#include "dungeon/effect.h"
#include "dungeon/effect/spell_effect.h"

/* Spell state for reachable tile travel and its spawned owner variants. */
typedef struct ReachableTileTravelBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x2];
    u16 direction;
    u16 phase_ticks;
    s16 travel_ticks;
    s16 active_children;
    u8 pad_16[0x2];
    ActorRecord *target;
} ReachableTileTravelBody;
/* The two distance scans share a position-sized prefix and the orientation result. */
typedef struct ReachableTileWork {
    ObjectPosition destination;
    GteOffset offset;
} ReachableTileWork;
typedef struct TravelSpinBody {
    ReachableTileTravelBody *owner;
    u8 pad04[12];
    u16 elapsed_ticks;
    u8 pad12[2];
    s16 duration;
} TravelSpinBody;
/* Body of the seven-colour spark spawn_owner_random_variant_effect spawns for the reachable tile travel spell
 * (its update is update_seven_color_spark_effect): the spell whose child count the update raises each tick, the
 * spark's phase, the updates counted in the phase, its colour variant, its drift duration and the spell's
 * target. */
typedef struct SevenColorSparkBody {
    ReachableTileTravelBody *owner;
    u8 pad_04[0xA];
    s16 phase;
    s16 elapsed_ticks;
    u16 variant;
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
    /* 0x70 */ SpriteScratchScreenPoint screen[4];
} RadialBandQuadScratch;
#define RADIAL_BAND_SCRATCH ((RadialBandQuadScratch *)0x1F800000)
/* The spark carries its spell and target into both callbacks of the radial bands. */
typedef struct RadialBandBody {
    ReachableTileTravelBody *owner;
    u8 pad_04[0x2];
    s16 frame;
    u16 tick;
    u16 duration;
    s16 scroll_u;
    s16 scroll_v;
    ActorRecord *target;
} RadialBandBody;
typedef struct ColoredOffsetSpriteBody {
    ReachableTileTravelBody *owner_context;
    u16 update_count;
    u16 state;
} ColoredOffsetSpriteBody;
void interpolate_view_parameters(ActorRecord *target, s32 gain_param, void *record);
void lower_animated_sprite(ColoredOffsetSpriteBody *counter_state, ObjectPosition *value_state, SpriteFrameState *status);
ObjectNodeHeader *create_colored_offset_sprite(ReachableTileTravelBody *owner, ObjectPosition *source_state, s32 render_param, RadialBandBody *ignored_context);
void cycle_seven_color_fade(RadialBandBody *effect, ObjectPosition *render_arg, struct SpriteFrameState *color_out);
s32 draw_indexed_shaded_quad(s32 texture_index, SpriteFrameState *color_source);
s32 draw_two_radial_effect_bands(RadialBandBody *effect, ObjectPosition *center, SpriteFrameState *draw_arg);
void create_randomized_radial_band_effect(SevenColorSparkBody *source, ObjectPosition *payload);
void update_seven_color_spark_effect(SevenColorSparkBody *obj, ObjectPosition *motion, SpriteFrameState *gfx);
s32 spawn_owner_random_variant_effect(ReachableTileTravelBody *owner, ObjectPosition *transform);
void advance_spinning_effect_motion(TravelSpinBody *owner, ObjectPosition *vec, SpriteFrameState *entity);
s32 spawn_owned_random_spin_effect(ReachableTileTravelBody *owner, ObjectPosition *source);
void advance_movement_toward_reachable_tile(ReachableTileTravelBody *state, ObjectPosition *motion_in, SpriteFrameState *render);
#include "engine/graphics/sprite_animation.h"
extern u8 seven_color_sprite_data[];
#include "dungeon/effect/screen.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "dungeon/system.h"
#endif
