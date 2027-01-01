#ifndef DUNGEON_MODULES_H
#define DUNGEON_MODULES_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "shared/sprite_part_command.h"
#include "dungeon/monster/block/expand_shrink_effect.h"

void expand_then_shrink_effect(ExpandShrinkEffectBody *effect, ObjectPosition *unused_position,
                               SpriteFrameState *sprite);

/* Color and lifetime of the rotating primitive created by the Block burst: create_randomized_rotated_effect (and
 * each module's create_gray_fading_sprite_slot_* copy) sets a 0x30 gray and a five-update lifetime;
 * fade_timed_primitive_effect (the modules' spin_and_fade_gray_sprite_slot_*) scales the gray into the sprite colour
 * by fade_ticks_left / 5 before decrementing fade_ticks_left and removes the node at zero. */
typedef struct TimedPrimitiveFade {
    /* PAD: Bytes 0x03-0x23, 0x26-0x79 keep the body layout. Nothing uses them after the node is cleared. */
    u8 red, green, blue;
    u8 pad_03[0x21];
    s16 fade_ticks_left;
    u8 pad_26[0x54];
    SpritePartTexture sprite_source;
} TimedPrimitiveFade;

/* Body of one segment of the radial effect bands (the block's effect, also placed in the module images):
 * create_radial_effect_bands allocates the node with flags 0x12, which puts the node's position record 0xC8
 * bytes after the body's start, installs update_radial_effect_band as its update callback and registers it under
 * project_linked_effect_quads, which draws the four vertices with their four colors as one shaded quad. */
typedef struct RadialBandSegment {
    /* 0x00 */ u8 base_r; /* Red target, briefly overridden by a flash on segments 0-3 during the hold. All channels
                           * fade out from base red. */
    /* 0x01 */ u8 base_g; /* Green target for the fade-in and hold, except for the flash on segments 0-3. */
    /* 0x02 */ u8 base_b; /* Blue target for the fade-in and hold, except for the flash on segments 0-3. */
    u8 pad_03;
    /* 0x04 */ SpriteColor vertex_colors[4]; /* color words copied into the shaded quad */
    u8 pad_14[0x08];
    /* 0x1C */ s16 phase; /* 0 fades in, 1 holds and starts the burst, 2 drifts and fades out */
    u8 pad_1E[0x06];
    /* 0x24 */ s16 ticks_left; /* updates left before removal */
    /* 0x26 */ s16 age; /* updates counted in phase 0, and in phase 1 by segments 0 to 3 */
    u8 pad_28[0x02];
    /* 0x2A */ s16 segment; /* index of the segment in its band, 0 to 7 */
    /* 0x2C */ s16 fade_in_delay; /* age at which the fade in starts, staggered by creation order */
    u8 pad_2E[0x16];
    /* 0x44 */ struct {
        s16 x;
        s16 y;
        s16 z;
    } vertices[4]; /* quad corners relative to the position */
    u8 pad_5C[0x1E];
    /* 0x7A */ u8 sprite_source[12]; /* copied from a template; the creator points the sprite's source at it */
    u8 pad_86[0x0E];
    /* 0x94 */ s32 velocity_x; /* added to the position each update in phase 2 */
    /* 0x98 */ s32 velocity_y;
    /* 0x9C */ s32 velocity_z;
} RadialBandSegment;

/* RadialBandSegment.segment selects the brightness boost, flash timing and burst emitter. */
enum RadialSegmentIndex {
    RADIAL_BURST_EMITTER_SEGMENT = 0, /* Emit the rotating sprites when this segment of the band starts to drift */
    RADIAL_SEGMENT_FLASH_DIM = 1, /* Apply the smallest extra brightness on the flashing side */
    RADIAL_SEGMENT_FLASH_BRIGHT = 2, /* Apply the intermediate brightness boost on the flashing side */
    RADIAL_SEGMENT_FLASH_PEAK = 3, /* First of the two segments whose color is raised the most */
    RADIAL_FLASH_SEGMENT_COUNT = 4, /* Flash only the first half of the segments, one after another */
    RADIAL_SEGMENT_STEADY_PEAK = 4, /* Second of the two segments whose color is raised the most */
    RADIAL_SEGMENT_STEADY_BRIGHT = 5, /* Apply the intermediate brightness boost on the steady side */
    RADIAL_SEGMENT_STEADY_DIM = 6, /* Apply the smallest extra brightness on the steady side */
    RADIAL_SEGMENT_STEADY_BASE = 7, /* Finish the band at base brightness without a flash or burst */
    RADIAL_SEGMENT_COUNT = 8, /* Create a quad for each octant around the band */
};

#include "shared/tile_object.h"
void choose_monster_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* RadialBandSegment.phase. */
enum RadialBandPhase {
    RADIAL_BAND_FADE_IN = 0, /* fade in */
    RADIAL_BAND_HOLD = 1, /* hold and start the burst */
    RADIAL_BAND_FADE_OUT = 2, /* drift and fade out */
};

/* TimedPrimitiveFade saves the starting brightness of the gray sprites in Block's burst. */
#define BLOCK_BURST_GRAY 0x30 /* Start every channel of the sprite and its saved fade color at the same gray level */

/* The band index selects the radius and height of each row of radial quads. */
enum RadialBand {
    RADIAL_BAND_BASE = 0, /* The cap below, from the center to the edge of the wall */
    RADIAL_BAND_WALL = 1, /* Keep both radii equal to form the vertical wall */
    RADIAL_BAND_CAP = 2, /* Join the upper edge of the wall to the raised center */
    RADIAL_BAND_COUNT = 3, /* Build a lower cap, a middle band and an upper cap */
};

/* The creation index determines RadialBandSegment.fade_in_delay. */
/* Start the last segment first and delay earlier segments by their distance from the end */
#define RADIAL_LAST_CREATION_INDEX 23

#endif
