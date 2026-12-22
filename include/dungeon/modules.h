#ifndef DUNGEON_MODULES_H
#define DUNGEON_MODULES_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "shared/sprite_part_command.h"
#include "dungeon/monster/block/expand_shrink_effect.h"

void expand_then_shrink_effect(ExpandShrinkEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *visual);

/* Color and lifetime of the rotating primitive created by the Block burst: create_randomized_rotated_effect (and
 * each module's create_gray_fading_sprite_slot_* copy) sets a 0x30 gray and a five-update lifetime;
 * fade_timed_primitive_effect (the modules' spin_and_fade_gray_sprite_slot_*) scales the gray into the sprite colour
 * by ticks / 5 each update and removes the node when ticks reaches zero. */
typedef struct TimedPrimitiveFade {
    /* PAD: Bytes 0x03-0x23, 0x26-0x79 keep the body layout. Nothing uses them after the node is cleared. */
    u8 red, green, blue;
    u8 pad_03[0x21];
    s16 ticks;
    u8 pad_26[0x54];
    SpritePartTexture sprite_source;
} TimedPrimitiveFade;

/* Body of one segment of the radial effect bands (the block's effect, also placed in the module images):
 * create_radial_effect_bands allocates the node with flags 0x12, which puts the node's position record 0xC8
 * bytes after the body's start, installs update_radial_effect_band as its update callback and registers it under
 * project_linked_effect_quads, which draws the four vertices with their four colors as one shaded quad. */
typedef struct RadialBandSegment {
    /* 0x00 */ u8 base_r; /* red level the fade in reaches and phase 1 holds; phase 2 fades all three channels from it */
    /* 0x01 */ u8 base_g; /* green level the fade in reaches and phase 1 holds */
    /* 0x02 */ u8 base_b; /* blue level the fade in reaches and phase 1 holds */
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
    /* 0x44 */ struct { s16 x; s16 y; s16 z; } vertices[4]; /* quad corners relative to the position */
    u8 pad_5C[0x1E];
    /* 0x7A */ u8 sprite_source[12]; /* copied from a template; the creator points the sprite's source at it */
    u8 pad_86[0x0E];
    /* 0x94 */ s32 velocity_x; /* added to the position each update in phase 2 */
    /* 0x98 */ s32 velocity_y;
    /* 0x9C */ s32 velocity_z;
} RadialBandSegment;



void update_block_attack_slot_c(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_block_attack_slot_d(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_block_attack_slot_f(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

/* Functions and data declared for other files. */
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/tile_object.h"
void choose_block_move_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);

/* RadialBandSegment.phase. */
enum RadialBandPhase {
    RADIAL_BAND_FADE_IN = 0, /* fade in */
    RADIAL_BAND_HOLD = 1, /* hold and start the burst */
    RADIAL_BAND_FADE_OUT = 2, /* drift and fade out */
};

#endif
