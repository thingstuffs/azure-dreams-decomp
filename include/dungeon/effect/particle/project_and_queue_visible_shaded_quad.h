#ifndef DUNGEON_OVL_1990800_H
#define DUNGEON_OVL_1990800_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/spell_effect.h"

/* Each sampled attachment supplies two corners of the next shaded quad. */
typedef struct FadingSequenceVertex {
    s16 x;
    s16 y;
    s16 z;
} FadingSequenceVertex;

/* State for the fading sprite sequence advanced by run_fading_sprite_sequence. */
typedef struct FadingSpriteSequenceBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x20];
    u16 countdown;
    FadingSequenceVertex attachment; /* get_sprite_attachment_vector writes only XYZ */
    u16 direction;
    u8 pad_36[0x2];
    u16 frame_count;
    u8 pad_3A[0x12];
    FadingSequenceVertex points[8]; /* Alternating outer and inner points. */
    s16 origin_x;
    s16 origin_y;
    s16 origin_z;
} FadingSpriteSequenceBody;

#include "modules/dungeon_native_abi.h"

/* Timer, origin, and local offset stored by follow_origin_and_fade_sprite. */
typedef struct OriginFollowingFadeSpriteBody {
    u8 pad_00[0x38];
    s16 ticks_remaining;
    s16 fade_divisor;
    u8 pad_3C[0x4];
    struct ObjectPosition *base_position;
    u16 offset_x;
    u16 offset_y;
    u16 offset_z;
    u8 pad_4A[0x38];
    u8 sprite_source[12];
} OriginFollowingFadeSpriteBody;

void run_fading_sprite_sequence(FadingSpriteSequenceBody *, ObjectPosition *, SpriteFrameState *);
void follow_origin_and_fade_sprite(OriginFollowingFadeSpriteBody *state, ObjectPosition *position, SpriteFrameState *sprite);

/* Bank flag: scalar declaration matches retail scheduling. */
extern s16 fading_quad_effect_updated;
extern SpritePartTexture fading_sprite_sequence_source;
extern SpritePartTexture visible_quad_payload_template;
extern SpritePartCommand origin_following_fade_sprite_source[];

/* The pulse and shaded-quad children share the countdown and inline sprite source.
 * The shaded-quad renderer also consumes all four vertex colors and coordinates. */
typedef struct FadingSequenceChildBody {
    u8 pad_00[0x0C];
    SpriteColor colors[4];
    SpriteColor initial_colors[4];
    u8 pad_2C[0x0C];
    s16 ticks_left;
    s16 duration;
    u8 pad_3C[0x10];
    FadingSequenceVertex vertices[4];
    u8 pad_64[0x1E];
    SpritePartTexture sprite_source;
} FadingSequenceChildBody;

s32 draw_linked_records_zero_depth_bias(struct FadingSequenceChildBody *record, ObjectPosition *transform, SpriteFrameState *object);
void pulse_timed_visual_brightness(struct FadingSequenceChildBody *effect, ObjectPosition *position, SpriteFrameState *visual);


/* Countdown initialized by create_fading_jittered_sprite. */
typedef struct QuarterColorFadeBody {
    u8 pad[0x38];
    s16 timer;
    s16 divisor;
    u16 phase;
} QuarterColorFadeBody;

void update_fading_quad_effect(QuarterColorFadeBody *effect, ObjectPosition *motion, SpriteFrameState *render_data);
void project_and_queue_visible_shaded_quad(FadingSequenceChildBody *quad, ObjectPosition *position, SpriteFrameState *object, s16 depth_bias);

#endif
