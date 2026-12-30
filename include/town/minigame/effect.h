#ifndef TOWN_MINIGAME_EFFECT_H
#define TOWN_MINIGAME_EFFECT_H
/* Minigame effect bodies, data and prototypes. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_source.h"
#include "town/scene/collection.h"

struct SpriteFrameState;

/* create_brief_randomized_particle.c */
void create_brief_randomized_particle(ObjectPosition *origin);

/* create_translucent_gradient_line.c */
union SpriteColor;
void create_translucent_gradient_line(TownCollectionLineUpdate update, const SVECTOR *vectors,
                                      const union SpriteColor *colors, struct TownCollectionSequence *sequence);

/* create_randomized_trail_particle.c */
void create_randomized_trail_particle(ObjectPosition *source_motion);

/* create_tinted_animated_particle.c */
void create_tinted_animated_particle(s32 color, s32 x, s32 y, s32 z);

/* retire_transient_line_effect.c */
void retire_transient_line_effect(struct TownCollectionLine *line);

/* follow_source_position_until_timer_expires.c */
void follow_source_position_until_timer_expires(SceneEffectCopyObject *effect, ObjectPosition *position,
                                                struct SpriteFrameState *sprite);

extern void *betting_column_sprite_sources[];
extern u8 *button_transition_direction_frames[];
extern SpriteSourceEntry randomized_trail_particle_frames[];

extern s32 casino_idle_field_mesh_ids[];
void move_particle_until_animation_ends(void *, ObjectPosition *, struct SpriteFrameState *);
struct BriefRandomParticleBody;
struct ObjectPosition;
void update_particle_until_timeout(struct BriefRandomParticleBody *particle, struct ObjectPosition *position,
                                   struct SpriteFrameState *unused_sprite);

/* The color argument of create_tinted_animated_particle selects the particle behavior. */
enum TakoParticleColor {
    /* Start a projectile burst particle black without the rising or translucent preset */
    TAKO_BURST_PARTICLE_COLOR = 0,
    /* Send the particle upward and add a quarter of its color to the background */
    TAKO_RISING_PARTICLE_COLOR = 0xF0F0F0,
};

#endif
