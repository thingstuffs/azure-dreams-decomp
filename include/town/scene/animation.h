#ifndef TOWN_SCENE_ANIMATION_H
#define TOWN_SCENE_ANIMATION_H
struct TownCollectionSequence;

#include "common.h"
#include "town/minigame/betting_game.h"
#include "town/minigame/phases.h"
#include "engine/menu.h"
#include "engine/text/glyph_body.h"
#include "shared/sprite_source.h"
#include "shared/sprite_part_command.h"
#include "shared/word_blocks.h"
#include "shared/entity.h"
#include "shared/town_state.h"

struct ObjectPosition;
struct SpriteFrameState;


struct MinigameImageAnimationObject;
void old_slots_cycle_jackpot_palettes(struct MinigameImageAnimationObject *callback);

/* Controller of the old mole game, shared with its moles and counter labels. */
typedef struct FallingSceneController {
    s16 state;
    s16 timer;
    u16 path_index;
    s16 score;
    s16 moles_surfaced;
    s16 spawns_left;
    u16 flags;
} FallingSceneController;


void old_mole_update_controller(FallingSceneController *self);
void old_mole_retire_label_on_completion(TextGlyphBody *label);
void old_mole_update_counter_text(TextGlyphBody *label);
void old_mole_fade_tile_on_completion(MenuLineBody *panel);
void old_mole_retire_on_countdown(TextGlyphBody *label);

struct RisingScorePanel;

/* Body of a tako projectile of the old minigame program; root is the target that threw it. */
typedef struct RisingEffectObject {
    /* 0x00 */ struct RisingScorePanel *thrower;
    /* 0x04 */ s32 velocity_x;
    /* 0x08 */ s32 accel_x;
    /* 0x0C */ s16 mode;
    /* 0x0E */ s16 timer;
    /* 0x10 */ u16 flags;
} RisingEffectObject;

/* old_snowball_create_line_cage.c */
void old_snowball_create_line_cage(struct TownCollectionSequence *sequence);

/* Callback entry points. */
void old_wheel_update_spin(BettingWheel *wheel, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void old_mole_update_mole(struct TownObjectRecord *obj, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void old_tako_update_projectile(RisingEffectObject *obj, struct ObjectPosition *state_in, struct SpriteFrameState *sprite);

/* Functions and data declared for other files. */
void old_wheel_update_bouncing_pickup(BettingCoin *coin, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

extern u16 town_motion_state_integer_position_alias[];
extern char timed_round_finish_label[16];
extern u16 falling_timed_object_hit_scale_x_table[6];
extern u16 falling_timed_object_hit_scale_y_table[6];
extern u8 devkit_mole_empty_interaction_script[];
void D_8052BC80(TextGlyphBody *);
extern u8 falling_timed_object_collision_bounds[];

extern struct SpritePartCommand rising_effect_split_negative_velocity_y_sprite_source[1];
extern struct SpritePartCommand rising_effect_split_positive_velocity_y_sprite_source[1];
extern u8 falling_timed_object_frames[];
extern void *falling_timed_object_sprite_source[]; /* the word after the frames */
extern u8 falling_timed_object_horizontal_frames[];
extern u8 falling_timed_object_vertical_frames[];
extern u8 falling_timed_object_spawn_frames[16];
extern u8 town_hud_two_phase_strip_backup_second_half_alias[];
extern u8 town_hud_image_data_third_segment_alias[];
extern u8 collection_center_image_cycle_tiles_alias[];
extern char old_mole_second_round_label[16];
extern TownRewardValues bouncing_score_pickup_reward_units;
extern struct SpriteSourceEntry scene_snowball_target_rebound_frames_a[];
extern struct SpriteSourceEntry scene_snowball_target_rebound_frames_b[];
extern struct SpriteSourceEntry scene_snowball_target_terminal_hit_frames[];
extern struct SpriteSourceEntry scene_snowball_target_finish_frames_a[];
extern struct SpriteSourceEntry scene_snowball_target_finish_frames_b[];
/* The frames that a hit target of the older snowball game can take. */
typedef struct SnowballLaunchFrames {
    struct SpriteSourceEntry *frames[3];
} SnowballLaunchFrames;
extern SnowballLaunchFrames scene_snowball_target_launch_animations;

extern const u8 devkit_score_empty_interaction_script[];

#endif
