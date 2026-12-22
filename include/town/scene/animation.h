#ifndef TOWN_SCENE_ANIMATION_H
#define TOWN_SCENE_ANIMATION_H
struct TownCollectionSequence;

#include "common.h"
#include "shared/entity.h"
#include "shared/town_state.h"

struct ObjectPosition;
struct SpriteFrameState;

void draw_wrapped_tile_column_vertical(s32 column, s32 symbol, s32 angle);

struct MinigameImageAnimationObject;
void animate_image_strips_signal_completion(struct MinigameImageAnimationObject *callback);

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

/* Labels in both rows point back to the controller. The second row reads a
 * value, level or count through value_source. The result label uses ticks. */
typedef struct FallingSceneLabel {
    s16 state;
    u16 ticks;
    char *text;
    s16 *value_source;
    FallingSceneController *owner;
    u32 color;
    s16 x;
    s16 y;
    u16 blend_mode;
    u16 clut;
} FallingSceneLabel;

/* Background panels use the cursor draw callback and carry the controller
 * link at +4 instead of the label's text pointer. */
typedef struct FallingScenePanel {
    s16 state;
    u16 ticks;
    FallingSceneController *owner;
    s32 color;
    s16 x;
    s16 y;
    u16 width;
    u16 height;
    s16 mode;
    u16 flags;
} FallingScenePanel;

typedef struct FallingTimedSceneObject {
    u8 pad_00[0x48];
    void *unk_48;
    u8 pad_4C[0x1C];
    s16 state;
    u8 pad_6A[0x2E];
    struct TownSpawnEntry *spawn_entry; /* the entry that spawned the object, or null */
    u8 pad_9C[0x4];
    s16 phase;
    u16 timer;
    u16 flags;
    u16 step_duration;
    u8 pad_A8[0x4];
    FallingSceneController *owner;
} FallingTimedSceneObject;

void run_menu_entry_animation(FallingSceneController *self);
void raise_object_flag_when_linked_flag_2(FallingSceneLabel *label);
void process_entry_and_raise_object_flag(FallingSceneLabel *label);
void fade_scene_color_after_linked_flag(FallingScenePanel *panel);
void raise_object_flag_when_countdown_expires(FallingSceneLabel *label);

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
void draw_rotating_collection_frame(struct TownCollectionSequence *sequence);

/* The controller keeps the center node and three choice panels.
 * Each node links back to the controller through its callback body. */
typedef struct BettingGame {
    /* 0x00 */ struct ObjectNodeHeader *center;
    /* 0x04 */ struct ObjectNodeHeader *panels[3];
    /* 0x10 */ s32 odds;
    /* 0x14 */ s32 bet;
    /* 0x18 */ s16 state;
    /* 0x1A */ u16 timer;
    /* 0x1C */ u16 frame;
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
    /* 0x54 */ u8 *motion_data;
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
    /* 0x50 */ u8 *motion_data;
    /* 0x54 */ s16 index;
} BettingPanel;

typedef struct BettingScoreSprite {
    s16 state;
    u16 phase;
    BettingGame *game;
} BettingScoreSprite;

/* Callback entry points. */
void animate_collection_center_sprite(CollectionCenterControlBody *ctrl, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void animate_falling_timed_object(struct FallingTimedSceneObject *obj, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void animate_rising_effect_object(RisingEffectObject *obj, struct ObjectPosition *state_in, struct SpriteFrameState *sprite);

/* Functions and data declared for other files. */
/* Copied into the new score node before its bouncing callback is installed. */
typedef struct BouncingScoreBody {
    s16 state;
    s16 timer;
    BettingGame *entity;
    u8 work[0x15];
    u8 scene_active;
    u8 pad1E[0x32];
    u8 *motion_data;
    s16 kind;
    s16 threshold;
} BouncingScoreBody;

typedef struct BettingCoinSpawnData {
    /* 0x00 */ BouncingScoreBody body;
    /* 0x58 */ ObjectPosition position;
    /* 0x70 */ s16 remaining[3]; /* ones, tens, hundreds */
    /* 0x76 */ u8 pad_76[0xA];
} BettingCoinSpawnData;

void animate_bouncing_score_object(BouncingScoreBody *st, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

extern u16 town_motion_state_integer_position_alias[];
extern char timed_round_finish_label[16];
extern u8 falling_timed_object_hit_scale_x_table[];
extern u8 falling_timed_object_hit_scale_y_table[];
extern u8 D_805266D8[];
void D_8052BC80(FallingSceneLabel *);
extern u8 falling_timed_object_collision_bounds[];

extern u8 rising_effect_split_negative_velocity_y_sprite_source[];
extern u8 rising_effect_split_positive_velocity_y_sprite_source[];
extern u8 falling_timed_object_frames[];
extern u8 falling_timed_object_horizontal_frames[];
extern u8 falling_timed_object_vertical_frames[];
extern u8 falling_timed_object_spawn_frames[16];
extern u8 town_hud_two_phase_strip_backup_second_half_alias[];
extern u8 town_hud_image_data_third_segment_alias[];
extern u8 collection_center_image_cycle_tiles_alias[];
extern char gym_survival_label[16];
struct TownCollectionLine;
void D_80528910(struct TownCollectionLine *line);
void D_8052BC34(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern TownRewardValues bouncing_score_pickup_reward_units;
extern u8 scene_snowball_target_rebound_frames_a[];
extern u8 scene_snowball_target_rebound_frames_b[];
extern u8 scene_snowball_target_terminal_hit_frames[];
extern u8 scene_snowball_target_finish_frames_a[];
extern u8 scene_snowball_target_finish_frames_b[];
/* Three words a routine copies into its scratch as one block. */
typedef struct SceneWordTriple {
    s32 word[3];
} SceneWordTriple;

extern SceneWordTriple scene_snowball_target_launch_animations;
extern SceneWordTriple falling_object_kind_values;
#endif
