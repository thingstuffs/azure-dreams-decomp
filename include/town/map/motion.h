#ifndef TOWN_MAP_MOTION_H
#define TOWN_MAP_MOTION_H
/* Prototypes of the functions defined in src/town/map/motion/ (one true prototype each; maintained by tools/headers). */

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

/* The initializer registers this sprite node and installs its idle and walk states. */
typedef struct TownWanderBody {
    SceneCollider scene;
    u8 pad_18[0x30];
    const u8 *interaction_script;
    u8 pad_4C[4];
    s32 unk_50;
    u8 pad_54[0x14];
    s16 state;
    u8 pad_6A[2];
    s16 ticks;
    u8 pad_6E[0x32];
    s16 tile_offset_y;
    s16 tile_offset_x;
    s16 previous_state;
    s16 direction;
    u8 pad_A8[4];
    s32 action_flags;
} TownWanderBody;

/* init_random_wander_object.c */
void init_random_wander_object(TownWanderBody *object, ObjectPosition *motion, struct SpriteFrameState *anim);

/* update_effect_motion_and_fade.c */
void update_effect_motion_and_fade(struct ShortLivedParticleBody *effect, ObjectPosition *motion_data, SpriteFrameState *display_data);

/* update_effect_motion_size_and_brightness.c */
void update_effect_motion_size_and_brightness(struct TownBurstParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite);

/* update_fading_effect_motion.c */
void update_fading_effect_motion(FadingEffectMotionObject *effect, ObjectPosition *motion, SpriteFrameState *primitive);

/* update_player_minigame_motion.c */
void update_player_minigame_motion(struct TownPlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite);

extern const u8 *random_wander_interaction_script_pointer;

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
