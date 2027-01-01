#ifndef DUNGEON_SPELL_BLIZZARD_SWORD_H
#define DUNGEON_SPELL_BLIZZARD_SWORD_H

#include "common.h"
#include "shared/vec3s.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/spell_effect.h"

/* State for the fading sprite sequence advanced by update_blizzard_sword_spell. */
typedef struct FadingSpriteSequenceBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x20];
    s16 countdown;
    Vec3s attachment; /* get_sprite_attachment_vector writes only XYZ */
    u16 direction;
    u8 pad_36[0x2];
    u16 frame_count;
    u8 pad_3A[0x12];
    Vec3s points[8]; /* Alternating outer and inner points. */
    s16 origin_x;
    s16 origin_y;
    s16 origin_z;
} FadingSpriteSequenceBody;

#include "dungeon/effect/sprite/unaligned_direction_steps.h"

/* Timer, origin, and local offset that create_origin_following_fade_sprite stores for follow_origin_and_fade_sprite. */
typedef struct OriginFollowingFadeSpriteBody {
    /* PAD: The 116 padding bytes (and two at the end) preserve body offsets. Source and traces show no use after the
     * node clear. */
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

void update_blizzard_sword_spell(FadingSpriteSequenceBody *, ObjectPosition *, SpriteFrameState *);
void follow_origin_and_fade_sprite(OriginFollowingFadeSpriteBody *body, ObjectPosition *position,
                                   SpriteFrameState *sprite);

/* Set by this overlay's effects. It is declared as a plain s16 because another form does not match. */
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
    u8 pad_3C[8];
    u16 angle_step; /* added to the sprite Z angle while fading */
    u8 pad_46[6];
    Vec3s vertices[4];
    u8 pad_64[0x1E];
    SpritePartTexture sprite_source;
} FadingSequenceChildBody;

s32 draw_linked_records_zero_depth_bias(struct FadingSequenceChildBody *quad, ObjectPosition *position,
                                        SpriteFrameState *sprite);
void pulse_timed_visual_brightness(struct FadingSequenceChildBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite);

/* Countdown initialized by create_fading_jittered_sprite. */
typedef struct QuarterColorFadeBody {
    /* PAD: Bytes 0x00-0x37 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad[0x38];
    s16 timer;
    s16 divisor;
    s16 animation_ticks;
} QuarterColorFadeBody;

void update_fading_quad_effect(QuarterColorFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void project_and_queue_visible_shaded_quad(FadingSequenceChildBody *quad, ObjectPosition *position,
                                           SpriteFrameState *sprite, s16 depth_bias);

#endif
