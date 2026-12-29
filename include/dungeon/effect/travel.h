#ifndef DUNGEON_EFFECT_TRAVEL_H
#define DUNGEON_EFFECT_TRAVEL_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "shared/animation_views.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/effect/spell_effect.h"


/* Target-tracking work passed at node +0x20 to update_deamirror_spell. The signed
 * packed tile pairs are compared together when the effect crosses a tile. */
/* UNION: update_deomirror_spell and update_deamirror_spell store the tile x and y bytes of the current tile and then
 * compare the previous and current tiles: update_deamirror_spell as one packed halfword, update_deomirror_spell as x
 * and y apart. */
typedef union TrackingTilePair {
    s16 packed;
    struct { s8 x; s8 y; } tile;
} TrackingTilePair;

typedef struct TrackingEffect {
    SpellEffectHeader spell;
    ObjectNodeHeader *child;
    u16 target_x;
    u16 target_y;
    s16 target_z;
    u8 flags;
    u8 pad_17;
    u16 tiles_left;
    s16 direction;
    u16 unk_1C;
    u8 pad_1E[2];
    TrackingTilePair current_tile;
    TrackingTilePair previous_tile;
    u8 pad_24[4];
    s16 sound_played;
} TrackingEffect;

/* Work of the effect update_deomirror_spell runs: the spell effect prefix, the target position, the packed tile pairs
 * compared when the effect crosses a tile, the child effect it spawns on arrival and a 16.16 height. */
typedef struct FollowBrightenEffect {
    SpellEffectHeader spell;
    u16 target_x; /* target world X, integer half */
    u16 target_y; /* target world Y, integer half */
    s16 target_z; /* target height the effect closes on, integer half */
    u8 flags; /* 4: the sprite was registered for drawing */
    u8 pad_13;
    u16 tiles_left; /* tiles left to cross before the effect fades */
    s16 direction; /* actor facing as a direction index 0..7 */
    s16 frame_count; /* updates since creation; its sine swings the effect up and down */
    u8 pad_1A[2];
    u8 pad_1C[2];
    TrackingTilePair current_tile;
    TrackingTilePair previous_tile;
    u8 pad_22[0xA];
    ObjectNodeHeader *child; /* the effect spawned on arrival; its node flags show completion */
    Fixed1616 height; /* travel height, 16.16 */
} FollowBrightenEffect;

/* Target and phase counter carried by the red tint effect emitted during travel. */
typedef struct BrighteningFollowerEffectBody {
    ActorRecord *target;
    u8 pad_04[0x6];
    s16 state;
    u8 pad_0C[0x10];
    u16 burst_count;
} BrighteningFollowerEffectBody;

/* The spark burst advances its sprite on every other update. */
typedef struct SparkBurstEffectBody {
    /* PAD: Bytes 0x00-0x1B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x1C];
    u16 animation_ticks;
} SparkBurstEffectBody;

/* State for each ring particle emitted while update_deamirror_spell is active. */
typedef struct RisingFadingEmitterBody {
    u8 pad_00[0xA];
    u16 state;
    u8 pad_0C[0x8];
    s16 height_limit;
    u8 pad_16[0x6];
    s16 frame_count;
    s16 initial_delay;
    u8 pad_20[0x4];
    s16 direction_index;
} RisingFadingEmitterBody;

void update_deamirror_spell(TrackingEffect *self, ObjectPosition *motion, SpriteFrameState *part);

void update_deomirror_spell(FollowBrightenEffect *self, ObjectPosition *motion, SpriteFrameState *part);

void advance_falling_fading_emitter(RisingFadingEmitterBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

/* Functions and data declared for other files. */
#include "shared/dungeon_moving_views.h"
void *create_tinted_travel_sprite(ObjectPosition *source_pos, s16 height_limit, s16 direction_index);

extern u8 dungeon_wind_reflect_gained_tail_message[9];
extern u16 warp_effect_palette_row[];
extern u8 warp_effect_texture_image[];
extern u8 warp_follower_ellipse_first_pass_parameters[12];
extern u8 warp_follower_ellipse_second_pass_parameters[12];
extern SpritePartCommand warp_follower_sprite_source[1];
extern u8 warp_phase_ellipse_parameters[9];
extern s8 warp_piece_effect_frames[];
extern u8 warp_piece_link_parents[];
extern SpritePartCommand warp_scatter_sprite_source[1];
extern u8 condition_projectile_ellipse_parameters[];
extern SpritePartCommand condition_projectile_sprite_source[];
extern s16 warp_effect_active_flag;

typedef struct WarpTrailMotion {
    u8 pad0[0x14];
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad1A[2];
    s16 current_x;
    s16 current_y;
    s16 current_z;
    u8 pad22[0xA];
    s16 state;
    u8 pad2E[2];
    s16 timer;
    u8 pad32[2];
    s16 effect_timer;
    u8 pad36[2];
    s16 segment_index;
} WarpTrailMotion;


/* Body of the trail sprite node created by spawn_warp_trail_sprites. */
typedef struct WarpTrailSpriteBody {
    /* PAD: Bytes 0x00-0x2F keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x30];
    s16 fade_parameter;
} WarpTrailSpriteBody;

void copy_anim_entry_and_widen_fields(MATRIX *dst, AnimEntry *src);
void fade_warp_color_by_quarter(WarpTrailSpriteBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* Work initialized by create_tinted_travel_sprite for its motion and fade callback. */
typedef struct TravelSpriteEffectBody {
    /* PAD: Bytes 0x00-0x13, 0x16-0x1D, 0x20-0x23 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x14];
    s16 height_limit;
    u8 pad_16[0x8];
    s16 double_direction_index;
    u8 pad_20[0x4];
    s16 direction_index;
} TravelSpriteEffectBody;

void apply_random_hp_gain(ActorRecord *target, s32 variant, ActorRecord *owner);

#endif
