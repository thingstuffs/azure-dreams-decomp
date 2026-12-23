#ifndef TOWN_MINIGAME_EFFECT_H
#define TOWN_MINIGAME_EFFECT_H
/* Prototypes of the functions defined in src/town/minigame/effect/. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_source.h"
#include "town/scene/collection.h"

/* Body of the casino display root: initialize_casino_minigame allocates it, links the spinning
 * model node and the three payout digit nodes and installs update_betting_effect; the model's
 * spin callback (SpinPhaseWork.owner) and the digits' callback (MinigameTransitionObject.owner)
 * read it back. */
typedef struct TownEffect {
    /* 0x00 */ struct ObjectNodeHeader *child; /* the spinning model node (SpinPhaseWork body) */
    /* 0x04 */ struct ObjectNodeHeader *digit_nodes[3]; /* the payout digit nodes */
    /* 0x10 */ s32 payout_scale;
    /* 0x14 */ s32 amount;
    /* 0x18 */ s16 state;
    /* 0x1A */ s16 timer; /* countdown of the betting states; the spin callback accumulates the wheel angle in it */
    /* 0x1C */ s16 count;
    /* 0x1E */ s16 ticks;
    /* 0x20 */ u16 flags;
    /* 0x22 */ s16 phase; /* 3 while no digit is chosen; a digit sets its index here */
    /* 0x24 */ s16 phase2; /* the sector the spin stopped in */
} TownEffect;

struct SpriteFrameState;

/* Body shared by the snowball scene effect creator and copy callback. */
typedef struct SceneEffectCopyObject {
    /* 0x00 */ u8 pad_00[0x2];
    /* 0x02 */ s16 timer;
    /* 0x04 */ ObjectPosition *source;
} SceneEffectCopyObject;

/* create_brief_randomized_particle.c */
void create_brief_randomized_particle(ObjectPosition *origin);

/* create_paired_vector_color_effect.c */
union SpriteColor;
void create_paired_vector_color_effect(TownCollectionLineUpdate update, const CollectionLineVector *vectors,
                                       const union SpriteColor *colors, struct TownCollectionSequence *sub_param);

/* create_randomized_trail_particle.c */
void create_randomized_trail_particle(ObjectPosition *source_motion);

/* create_tinted_animated_particle.c */
void create_tinted_animated_particle(s32 color, s32 x, s32 y, s32 z);

/* retire_transient_line_effect.c */
void retire_transient_line_effect(struct TownCollectionLine *line);

/* copy_scene_effect_until_timer_expires.c */
void copy_scene_effect_until_timer_expires(SceneEffectCopyObject *effect, ObjectPosition *position, struct SpriteFrameState *sprite);

extern void *betting_column_sprite_sources[];
extern u8 *button_transition_direction_frames[];
extern SpriteSourceEntry randomized_trail_particle_frames[];

extern s32 transition_mode_sources[];
void move_particle_until_animation_ends(void *, ObjectPosition *, struct SpriteFrameState *);
struct BriefRandomParticleBody;
struct ObjectPosition;
void advance_particle_until_timeout(struct BriefRandomParticleBody *record_data, struct ObjectPosition *motion, struct SpriteFrameState *unused_sprite);

#endif
