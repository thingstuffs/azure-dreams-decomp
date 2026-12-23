#ifndef DUNGEON_OVL_19D2800_H
#define DUNGEON_OVL_19D2800_H
#include "modules/dungeon_native_abi.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/spell_effect.h"

/* Timed spell that creates a textured sprite and a separate radial grid. */
typedef struct DirectionalTargetSpell {
    /* PAD: Bytes 0x0C-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader effect;
    u8 pad_0C[0x44];
    s16 ticks_left;
    s16 child_flags;
} DirectionalTargetSpell;

/* Allocated by the directional effect and used by its grid draw and age callbacks. */
typedef struct RadialGridEffectBody {
    /* PAD: The 62 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    DirectionalTargetSpell *owner;
    s16 center_x;
    s16 center_y;
    u8 pad_08[4];
    s16 origin_x;
    s16 origin_y;
    u16 origin_z;
    u8 pad_12[0x36];
    s16 age;
    u8 pad_4A[2];
    s16 initialized;
} RadialGridEffectBody;

void update_radial_grid_area_strike_spell(DirectionalTargetSpell *effect, ObjectPosition *position);
void advance_radial_grid_age_and_expire(RadialGridEffectBody *body);
s32 draw_fading_radial_effect_grid(RadialGridEffectBody *grid);

/* Textured child created in the first phase of the directional spell. */
typedef struct SpriteEffect {
    DirectionalTargetSpell *owner;
    u8 pad_04[0x18];
    Fixed1616 x;
    Fixed1616 y;
    Fixed1616 z;
    u8 pad_28[0x18];
    u16 tex_u;
    u16 tex_v;
    u16 tex_width;
    u16 tex_height;
    s16 age;
    s16 ticks_left;
    s16 phase;
    s16 size;
    u16 tpage;
    u16 clut;
} SpriteEffect;

void update_animated_target_effect(SpriteEffect *effect);
s32 draw_linked_sprite_effect_quads(SpriteEffect *);
/* Scattered sprite with an owner flag and an initialized state slot. */
typedef struct AnimatedTargetParticle {
    /* PAD: Bytes 0x04-0x4B, 0x4E-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    DirectionalTargetSpell *owner;
    u8 pad_04[0x48];
    s16 initial_state;
} AnimatedTargetParticle;

void mark_owner_while_sprite_animates(AnimatedTargetParticle *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);

#endif
