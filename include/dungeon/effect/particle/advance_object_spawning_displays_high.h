#ifndef DUNGEON_OVL_1960800_H
#define DUNGEON_OVL_1960800_H

struct ObjectNodeHeader;
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"
#include "shared/dungeon_effect_views.h"
#include "common.h"
#include "modules/dungeon_native_abi.h"
#include "shared/entity.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/libgte.h"
#include "dungeon/effect/particle/display_copy_records.h"
typedef struct RotatingCountdownSpriteBody {
    /* PAD: Bytes 0x00-0x29, 0x2C-0x71 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 ticks_remaining;
    u8 pad_2C[0x46];
    SpritePartTexture part; /* single command installed in this node's sprite */
} RotatingCountdownSpriteBody;

/* The minigame consumer keeps this legacy spelling while the dungeon body uses the full type. */
typedef DisplaySpawnerEffectBody S_800243D8_0;

typedef struct TintAnimationBody {
    /* PAD: Bytes 0x00-0x29 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 timer;
} TintAnimationBody;
typedef struct PackedSpriteEffectBody {
    /* PAD: Bytes 0x00-0x29, 0x2C-0x71 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 remaining;
    u8 pad_2C[0x46];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here) */
} PackedSpriteEffectBody;
void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);
extern s16 tint_particle_effect_updated;
extern SpritePartTexture tint_particle_sprite_data;

/* The tint spawner copies the texture command. The import also holds four bytes beyond it. */
typedef struct TintParticleSpriteSource {
    SpritePartTexture part;
    u8 trailing_bytes[4];
} TintParticleSpriteSource;

extern const TintParticleSpriteSource tint_particle_sprite_source;
void spawn_free_slot_display_effect(DisplaySpawnerEffectBody *owner);
void create_free_slot_display_spawner(SpellEffectHeader *owner, ObjectPosition *unused_position, SpriteFrameState *unused_sprite);
s32 draw_brightness_scaled_point_chain(PointRecord *first_point, ObjectPosition *first_position);
void lower_timed_effect_position(PointRecord *point, ObjectPosition *position);
void spawn_lowering_effect_under_parent(struct ObjectNodeHeader *parent_node, s32 direction, s32 color, s32 brightness, s16 x_offset, s16 y_offset, s16 z_offset);
void expand_rotating_countdown_sprite(RotatingCountdownSpriteBody *countdown_state, ObjectPosition *unused_position, SpriteFrameState *animation_state);
void advance_timed_effect_animation(TintAnimationBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void tick_packed_sprite_countdown(PackedSpriteEffectBody *body);
void *create_packed_sprite_effect(SpellEffectHeader *source, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, const SpritePartTexture *packed_data, s32 render_param, s32 render_x, s32 render_y, s32 render_mode);
/* Work at node +0x20 for advance_actor_tint_particle_sequence. Attachment
 * coordinates are returned by get_sprite_attachment_vector; the previous and
 * midpoint copies seed the particles between successive attachment positions. */
typedef struct TintParticleSequence {
    SpellEffectHeader spell;
    u16 attachment_x;
    u16 attachment_y;
    u16 attachment_z;
    s16 previous_x;
    s16 previous_y;
    s16 previous_z;
    s16 midpoint_x;
    s16 midpoint_y;
    s16 midpoint_z;
    u8 pad_1E[2];
    s16 timer;
    u8 pad_22[4];
    s16 facing;
    u8 pad_28[2];
    u16 tick;
    u8 pad_2C[0x38];
    void *display_a;
    void *display_b;
} TintParticleSequence;

typedef void (*TintParticleSequenceCallback)(TintParticleSequence *effect, ObjectPosition *position,
                                             SpriteFrameState *sprite);

void advance_actor_tint_particle_sequence(TintParticleSequence *effect, ObjectPosition *effect_pos, SpriteFrameState *effect_data);

#endif
