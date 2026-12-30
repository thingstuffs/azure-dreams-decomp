#ifndef TOWN_MAP_MOTION_H
#define TOWN_MAP_MOTION_H
/* Prototypes of the functions defined in src/town/map/motion/. */

#include "common.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/town_object.h"
#include "town/scene/list_setup.h"

struct SpriteFrameState;
struct TownPlayerRecord;
struct InputRecord;
extern struct InputRecord race_track_exit_map_change;
struct ShortLivedParticleBody;
struct TownBurstParticleBody;

typedef struct FadingEffectMotionObject {
    u8 pad_00[0x2];
    s16 timer;
    s32 velocity_z_acceleration;
} FadingEffectMotionObject;

/* init_random_wander_object.c */
void init_random_wander_object(struct TownObjectRecord *body, ObjectPosition *position,
                               struct SpriteFrameState *sprite);

/* update_effect_motion_and_fade.c */
void update_effect_motion_and_fade(struct ShortLivedParticleBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite);

/* update_effect_motion_size_and_brightness.c */
void update_effect_motion_size_and_brightness(struct TownBurstParticleBody *body, ObjectPosition *position,
                                              SpriteFrameState *sprite);

/* update_fading_effect_motion.c */
void update_fading_effect_motion(FadingEffectMotionObject *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* update_player_minigame_motion.c */
void update_player_minigame_motion(struct TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

extern u8 *random_wander_interaction_script_pointer;

extern SpriteSourceEntry *town_wander_walk_sprite_sources[4];
extern SpriteSourceEntry town_wander_state_64_start_sprites[];
extern SpriteSourceEntry town_wander_state_64_repeat_sprites[];
extern SpriteSourceEntry town_wander_state_64_finish_sprites[];
extern SpriteSourceEntry town_wander_state_96_start_sprites[];
extern SpriteSourceEntry town_wander_state_96_finish_sprites[];
extern SpriteSourceEntry town_wander_state_97_finish_sprites[];
extern SpriteSourceEntry town_wander_state_128_start_sprites[];
extern SpriteSourceEntry town_wander_state_128_repeat_sprites[];
extern SpriteSourceEntry town_wander_state_128_finish_sprites[];

#endif
