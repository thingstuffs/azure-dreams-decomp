#ifndef TOWN_MINIGAME_H
#define TOWN_MINIGAME_H
struct SpriteFrameState;
struct ObjectPosition;
#include "town/minigame/object.h"
#include "shared/sprite_part_command.h"

#include "common.h"
#include "town/scene/collection.h"
#include "town/scene/collision.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/scene.h"
#include "town/minigame/pickup_data.h"
#include "town/minigame/effect.h"
#include "town/minigame/state.h"
struct BettingWheel;

/* BouncingPickupAfterHitObject.state: a coin that the slot machine pays out. The player takes it from SLOT_COIN_SETTLES on. */
enum SlotCoinState {
    SLOT_COIN_FALLS = 0,
    SLOT_COIN_BOUNCES_AWAY = 1, /* away from the machine, jumping */
    SLOT_COIN_SETTLES = 2, /* on the spot */
    SLOT_COIN_LIES = 3,
    SLOT_COIN_BLINKS = 4,
    SLOT_COIN_GONE = 255, /* taken or lost */
};

/* Slot-payout pickup body received by update_slot_payout_coin. */
typedef struct BouncingPickupAfterHitObject {
    /* 0x00 */ SlotMachineBody *slot_state;
    /* 0x04 */ s16 state;
    /* 0x06 */ s16 timer;
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ const u8 *interaction_script;
    /* 0x54 */ s16 denomination;
} BouncingPickupAfterHitObject;

/* Body of a timed-sound node, created by create_timed_sound behind the node header. */
typedef struct TimedSoundObject {
    /* PAD: Bytes 0x00-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    /* 0x00 */ u8 pad_00[0x50];
    /* 0x50 */ s16 state;
    /* 0x52 */ s16 timer;
} TimedSoundObject;

/* State and countdown for the slot-machine image animation. */
typedef struct MinigameImageAnimationObject {
    /* PAD: Bytes 0x00-0x5B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    /* 0x00 */ u8 pad_00[0x5C];
    /* 0x5C */ s16 state;
    /* 0x5E */ s16 timer;
} MinigameImageAnimationObject;

typedef struct MinigameGaugeBody {
    /* 0x00 */ SlotMachineBody *machine;
    /* 0x04 */ s16 state;
    /* 0x06 */ s16 timer;
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ const u8 *interaction_script;
} MinigameGaugeBody;

struct TakoChildNode;

/* Owner state of the three-target tako shuffle minigame (the body of the node initialize_tako_minigame
 * allocates and gives update_tako_minigame). */
typedef struct TakoMinigameState {
    /* 0x00 */ struct TakoChildNode *targets[3]; /* the three target nodes */
    /* 0x0C */ s16 state; /* enum TakoGameState */
    /* 0x0E */ s16 timer;
    /* 0x10 */ s16 round;
    /* 0x12 */ s16 shots_launched;
    /* 0x14 */ s16 score;
    /* 0x16 */ u16 press_ticks;
    /* 0x18 */ s16 timing_pattern;
    /* 0x1A */ u16 flags; /* enum TakoGameFlag */
} TakoMinigameState;

/* Body of a tako projectile. update_tako_target fills one from the target's timing table while the minigame state's
 * TAKO_GAME_THROW is set, and create_tako_projectile copies it into a new node, the only one that installs
 * update_tako_shot: phase 1 accelerates it along X; close to the player the minigame press_ticks
 * decides between a deflection (3 to 5: two points, and ten more on the tenth deflection for that target) and a
 * one-point hit (6 to 9), and a projectile that gets past (X at or below 0x427FFFF) bursts instead. */
typedef struct TakoProjectileBody {
    /* 0x00 */ struct TakoChildBody *target; /* the target that threw it; the updater sets and clears the target's flags */
    /* 0x04 */ s32 velocity_x; /* added to the position's X in the flight phases (1 and 3); a deflection sets it to
                              * 0x180000 and a one-point hit hands it to the sparks */
    /* 0x08 */ s32 acceleration_x; /* added to velocity_x each phase-1 update */
    /* 0x0C */ s16 phase; /* 0 wind-up, 1 flight, 2 and 4 particle bursts, 3 flight after a deflection, 0xFF removal */
    /* 0x0E */ s16 timer; /* ticks left in the wind-up and burst phases */
    /* 0x10 */ u16 flags; /* TAKO_SHOT_ANSWERED */
} TakoProjectileBody;

/* Body of the two shrinking sprites a one-point hit leaves: update_tako_shot creates them
 * and installs drift_and_shrink_reaction_effect, the only one to do so, which moves them by drift_x and keeps the
 * target's live-projectile flag set until they have shrunk away. */
typedef struct TakoHitSparkBody {
    /* 0x00 */ struct TakoChildBody *target; /* the target of the projectile that left them */
    /* 0x04 */ s32 drift_x; /* the projectile's velocity_x when it was hit, added to X each update */
} TakoHitSparkBody;

struct KeimaState;

/* Body of the race-track grid and marker sprites: start_race_track_minigame allocates twelve
 * (allocate_flagged_object_node(0x136)), stores the race-track owner and installs run_timed_value_decrease, which, once
 * the owner's stage is KEIMA_RACE_GALLOP, moves the sprite by -16 along Y on each of 24 updates and adds 320 to Y when
 * the stage is below that again. */
typedef struct TimedValueDecreaseObject {
    /* 0x00 */ struct KeimaState *owner;
    /* 0x04 */ u8 pad_04[0x14];
    /* 0x18 */ s16 state;
    /* 0x1A */ s16 timer;
} TimedValueDecreaseObject;

/* initialize_minigame_display.c */
void initialize_minigame_display(SpritePartTexture *glyphs);

/* Object-pool callbacks: motion is the separate node +8 position record. */
void update_bouncing_pickup(BettingCoin *pickup, ObjectPosition *motion, SpriteFrameState *sprite);
void update_slot_payout_coin(BouncingPickupAfterHitObject *pickup, ObjectPosition *motion, SpriteFrameState *sprite);
void update_snowball_minigame_actor(TownCollectionActor *object, ObjectPosition *motion, SpriteFrameState *sprite);
void animate_wheel_sign(BettingSign *sign, ObjectPosition *motion);

void update_snowball_minigame(TownCollectionSequence *scene);

void create_slot_machine_objects(void);

/* Callback entry points. */
struct PairedIndicators;
s32 draw_depth_sorted_line_nodes(struct PairedIndicators *indicators, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void fade_falling_particle_until_done(void *effect, ObjectPosition *motion, SpriteFrameState *visual);
struct GymMeshWork;
struct LitMeshSprite;
void rotate_gym_mesh_y(struct GymMeshWork *work, ObjectPosition *position, struct LitMeshSprite *sprite);
void rotate_gym_mesh_x(struct GymMeshWork *work, ObjectPosition *position, struct LitMeshSprite *sprite);
void tick_scene_value_text(TextGlyphBody *message);
void tick_summed_scene_value_text(TextGlyphBody *text);
void tick_timed_sound(TimedSoundObject *object);
struct TextGlyphBody;
void update_linked_four_column_number(struct TextGlyphBody *sprite_object);
void cycle_slot_jackpot_palettes(MinigameImageAnimationObject *anim);
void update_slot_reel(SlotReelBody *reel);
void run_timed_value_decrease(TimedValueDecreaseObject *sequence, ObjectPosition *position);

/* initialize_casino_minigame.c: the casino image (town +0x79D800) loads at 0x80020000. */
s32 initialize_casino_minigame(void);
/* Update callbacks that it installs. */
void update_wheel_betting_round(BettingGame *game);
void update_wheel_bet_field(BettingPanel *panel, ObjectPosition *position, LitMeshSprite *display);
/* Mode-three record setup (town/scene/configure_set_mode_n_d.c) as the minigame constructors call it. */
#include "town/data.h"
extern SpritePartTexture casino_banner_glyph_buffer[];
extern CollisionBounds casino_main_model_bounds[]; /* bounds of the betting model's scene node */
extern CollisionBounds casino_digit_bounds[];
extern s32 casino_digit_source_ids[];            /* payout digit mesh ids */
struct KeimaPathActor;

struct KeimaPathActor;
void update_racer_sprite_direction(struct KeimaPathActor *orientation, struct KeimaPathActor *state_ptr, SpriteFrameState *sprite);

/* Functions and data declared for other files. */
void create_timed_sound(s16 timer);
void draw_scrolling_column(s16 column, s16 tile_index, s16 scroll_y);


struct ObjectStatePositionObject;
void update_turning_mesh_and_move_player(struct ObjectStatePositionObject *self, ObjectPosition *position, struct LitMeshSprite *mesh_sprite);

void create_tako_projectile(TakoProjectileBody *init_data, s32 pos_y, s32 unused_effect_arg);
s32 initialize_mole_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);

struct EffectPhaseTimer16;
void create_snowball_targets(struct TownCollectionSequence *owner);
void create_rotating_layered_line_cage(struct TownCollectionSequence *effect);
void load_race_track_resource(void);
void load_casino_module(void);
void load_minigame_module(void);
void update_pool_cleaning_effect(struct EffectPhaseTimer16 *effect, ObjectPosition *motion, SpriteFrameState *sprite_data);

/* The callers pass four arguments to each of these, but none is used. */
s32 initialize_tako_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);
s32 initialize_snowball_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);
s32 initialize_gym_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);

extern u8 snowball_actor_jump_animation[];
struct TownPlayerRecord;
void update_gym_lane_selection(struct TownPlayerRecord *unused, ObjectPosition *object);
extern u8 mogura_horizontal_frames[];
extern u8 mogura_vertical_frames[];

/* Three text addresses, one per column, that initialize_mole_minigame copies and stores into its column text
 * sprites (refresh_mogura_counter_text writes the counters' digits into the second table's texts). */
typedef struct MoleColumnTexts {
    char *texts[3];
} MoleColumnTexts;

extern MoleColumnTexts mogura_counter_label_texts;

struct KeimaSelectionMenu;
struct TextGlyphBody;
struct ObjectPosition;
struct SpriteFrameState;
void format_pickup_reward_total(struct TextGlyphBody *text_value, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void update_snowball_target(struct SnowballTargetBody *, ObjectPosition *, SpriteFrameState *);
struct KeimaExitState;
void format_race_track_time_text(struct KeimaExitState *);
void update_keima_view_actor_facing_and_frames(struct KeimaPathActor *, ObjectPosition *, SpriteFrameState *);
void animate_slot_lever(MinigameGaugeBody *, ObjectPosition *, struct LitMeshSprite *);
void update_slot_pay_line_indicators(struct PairedIndicators *indicators, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
struct TakoChildBody;
void update_tako_target(struct TakoChildBody *, ObjectPosition *, SpriteFrameState *);
void update_tako_minigame(TakoMinigameState *);
extern ObjectNodeHeader *race_track_payout_widget;

struct KeimaFadeState;
void advance_timed_color_fade(struct KeimaFadeState *effect, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
extern u8 snowball_target_rebound_frames_a[0x28];
extern u8 snowball_target_rebound_frames_b[0x68];
extern u8 snowball_target_terminal_hit_frames[0x40];
extern u8 snowball_target_finish_frames_a[0x28];
extern u8 snowball_target_finish_frames_b[0x28];

struct TownCollectionLine;

/* Linked copy of draw_translucent_gradient_line_list. */
s32 draw_translucent_gradient_line_list(struct TownCollectionLine *, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

extern const u8 slot_machine_empty_interaction_script[];

#endif
