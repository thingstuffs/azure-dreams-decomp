#ifndef DUNGEON_SPELL_FLAY_FINGER_H
#define DUNGEON_SPELL_FLAY_FINGER_H
struct ObjectPosition;
struct SpriteFrameState;

struct ObjectNodeHeader;
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"
#include "shared/dungeon_effect_views.h"
#include "common.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/entity.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/libgte.h"
#include "dungeon/effect/particle/display_copy_records.h"

typedef struct TintAnimationBody {
    /* PAD: Bytes 0x00-0x29 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 timer;
} TintAnimationBody;
/* Body of a timed sprite that holds its one texture command: the two layers of the image that the spell draws into
 * one texture, and the flash that grows and turns over it. */
typedef struct PackedSpriteEffectBody {
    /* PAD: Bytes 0x00-0x29, 0x2C-0x71 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 remaining; /* updates left until the sprite is removed */
    u8 pad_2C[0x46];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here) */
} PackedSpriteEffectBody;
extern s16 tint_particle_effect_updated;
extern SpritePartTexture tint_particle_sprite_data;

/* The tint spawner copies the texture command. The import also holds four bytes beyond it. */
typedef struct TintParticleSpriteSource {
    SpritePartTexture part;
    u8 trailing_bytes[4];
} TintParticleSpriteSource;

extern const TintParticleSpriteSource tint_particle_sprite_source;
void spawn_red_player_afterimage(DisplaySpawnerEffectBody *owner);
void create_red_player_afterimage_spawner(SpellEffectHeader *owner, ObjectPosition *unused_position,
                                          SpriteFrameState *unused_sprite);
s32 draw_brightness_scaled_point_chain(PointRecord *first_point, struct ObjectPosition *first_position,
                                       struct SpriteFrameState *unused_sprite);
void raise_and_fade_point(PointRecord *point, ObjectPosition *position);
void spawn_rising_point_near_parent(struct ObjectNodeHeader *parent_node, s32 direction, s32 color, s32 brightness,
                                    s16 x_offset, s16 y_offset, s16 z_offset);
void expand_rotating_countdown_sprite(PackedSpriteEffectBody *countdown_state, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite);
void update_timed_tint_animation(TintAnimationBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void tick_packed_sprite_countdown(PackedSpriteEffectBody *body);
PackedSpriteEffectBody *create_packed_sprite_effect(SpellEffectHeader *source, ObjectPosition *unused_position,
                                                    SpriteFrameState *unused_sprite,
                                                    const SpritePartTexture *packed_data, s32 blend_mode, s32 scale_x,
                                                    s32 scale_y, s32 red);
/* Work at node +0x20 for update_flay_finger_spell. Attachment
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
    PackedSpriteEffectBody *clearing_display;
    PackedSpriteEffectBody *overlay_display;
} TintParticleSequence;

typedef void (*TintParticleSequenceCallback)(TintParticleSequence *effect, ObjectPosition *position,
                                             SpriteFrameState *sprite);

void update_flay_finger_spell(TintParticleSequence *effect, ObjectPosition *position, SpriteFrameState *sprite);

#endif
