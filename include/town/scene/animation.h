#ifndef TOWN_SCENE_ANIMATION_H
#define TOWN_SCENE_ANIMATION_H
struct TownCollectionSequence;

#include "common.h"
#include "engine/menu.h"
#include "engine/text/glyph_body.h"
#include "shared/word_blocks.h"
#include "shared/entity.h"
#include "shared/town_state.h"

struct ObjectPosition;
struct SpriteFrameState;


struct MinigameImageAnimationObject;
void old_slots_cycle_jackpot_palettes(struct MinigameImageAnimationObject *callback);

/* Controller shared by the timed actor creator and its falling objects. */
typedef struct FallingSceneController {
    s16 state;
    s16 timer;
    u16 phase;
    s16 value;
    s16 level;
    s16 count;
    u16 flags;
} FallingSceneController;


void old_mole_update_controller(FallingSceneController *self);
void old_mole_retire_label_on_completion(TextGlyphBody *label);
void old_mole_update_counter_text(TextGlyphBody *label);
void old_mole_fade_tile_on_completion(MenuLineBody *panel);
void old_mole_retire_on_countdown(TextGlyphBody *label);

struct RisingScorePanel;

/* Body of the rising effect object: root link, mode, and per-frame state. */
typedef struct RisingEffectObject {
    /* 0x00 */ struct RisingScorePanel *root;
    /* 0x04 */ s32 velocity_x;
    /* 0x08 */ s32 accel_x;
    /* 0x0C */ s16 mode;
    /* 0x0E */ s16 timer;
    /* 0x10 */ u16 flags;
} RisingEffectObject;

/* draw_rotating_collection_frame.c */
void old_snowball_create_line_cage(struct TownCollectionSequence *sequence);

/* The controller keeps the center node and three choice panels.
 * Each node links back to the controller through its callback body. */
typedef struct BettingGame {
    /* 0x00 */ struct ObjectNodeHeader *center;
    /* 0x04 */ struct ObjectNodeHeader *panels[3];
    /* 0x10 */ s32 odds;
    /* 0x14 */ s32 bet;
    /* 0x18 */ s16 state;
    /* 0x1A */ s16 timer;
    /* 0x1C */ s16 frame;
    /* 0x1E */ u16 bet_units;
    /* 0x20 */ u16 flags;
    /* 0x22 */ s16 selection;
    /* 0x24 */ s16 result;
} BettingGame;

typedef struct CollectionCenterControlBody {
    /* 0x00 */ BettingGame *work;
    /* 0x04 */ s32 previous_x;
    /* 0x08 */ s32 previous_y;
    /* 0x0C */ u8 motion_work[0x48];
    /* 0x54 */ const u8 *interaction_script;
    /* 0x58 */ ObjectPosition saved_position;
    /* 0x70 */ s16 phase;
    /* 0x72 */ u16 phase_value;
    /* 0x74 */ u16 stop_ticks;
} CollectionCenterControlBody;

typedef struct BettingPanel {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 pad_02[2];
    /* 0x04 */ BettingGame *game;
    /* 0x08 */ u8 motion_work[0x48];
    /* 0x50 */ const u8 *interaction_script;
    /* 0x54 */ s16 index;
} BettingPanel;

typedef struct BettingScoreSprite {
    s16 state;
    u16 phase;
    BettingGame *game;
} BettingScoreSprite;

/* Callback entry points. */
void old_wheel_update_spin(CollectionCenterControlBody *ctrl, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void old_mole_update_mole(struct TownObjectRecord *obj, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void old_tako_update_projectile(RisingEffectObject *obj, struct ObjectPosition *state_in, struct SpriteFrameState *sprite);

/* Functions and data declared for other files. */
/* Copied into the new score node before its bouncing callback is installed. */
typedef struct BouncingScoreBody {
    s16 state;
    s16 timer;
    BettingGame *entity;
    u8 work[0x15];
    u8 scene_active;
    u8 pad1E[0x32];
    const u8 *interaction_script;
    s16 kind;
    s16 threshold;
} BouncingScoreBody;

typedef struct BettingCoinSpawnData {
    /* 0x00 */ BouncingScoreBody body;
    /* 0x58 */ ObjectPosition position;
    /* 0x70 */ s16 remaining[3]; /* ones, tens, hundreds */
    /* 0x76 */ u8 pad_76[0xA];
} BettingCoinSpawnData;

void old_wheel_update_bouncing_pickup(BouncingScoreBody *st, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

extern u16 town_motion_state_integer_position_alias[];
extern char timed_round_finish_label[16];
extern u16 falling_timed_object_hit_scale_x_table[6];
extern u16 falling_timed_object_hit_scale_y_table[6];
extern u8 D_805266D8[];
void D_8052BC80(TextGlyphBody *);
extern u8 falling_timed_object_collision_bounds[];

extern u8 rising_effect_split_negative_velocity_y_sprite_source[];
extern u8 rising_effect_split_positive_velocity_y_sprite_source[];
extern u8 falling_timed_object_frames[];
extern void *falling_timed_object_sprite_source[]; /* the word after the frames */
extern u8 falling_timed_object_horizontal_frames[];
extern u8 falling_timed_object_vertical_frames[];
extern u8 falling_timed_object_spawn_frames[16];
extern u8 town_hud_two_phase_strip_backup_second_half_alias[];
extern u8 town_hud_image_data_third_segment_alias[];
extern u8 collection_center_image_cycle_tiles_alias[];
extern char gym_survival_label[16];
extern TownRewardValues bouncing_score_pickup_reward_units;
extern u8 scene_snowball_target_rebound_frames_a[];
extern u8 scene_snowball_target_rebound_frames_b[];
extern u8 scene_snowball_target_terminal_hit_frames[];
extern u8 scene_snowball_target_finish_frames_a[];
extern u8 scene_snowball_target_finish_frames_b[];
extern WordBlock12 scene_snowball_target_launch_animations;

extern const u8 devkit_score_empty_interaction_script[];

#endif
