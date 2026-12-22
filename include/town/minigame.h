#ifndef TOWN_MINIGAME_H
#define TOWN_MINIGAME_H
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
struct SpinPhaseWork;

/* Slot-payout pickup body received by update_bouncing_pickup_after_hit. */
typedef struct BouncingPickupAfterHitObject {
    /* 0x00 */ SlotMachineBody *slot_state;
    /* 0x04 */ s16 state;
    /* 0x06 */ s16 timer;
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ void *payout_callback;
    /* 0x54 */ s16 denomination;
} BouncingPickupAfterHitObject;

/* Body of a timed-sound node, created by create_timed_sound behind the node header. */
typedef struct TimedSoundObject {
    /* PAD: Bytes 0x00-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    /* 0x00 */ u8 pad_00[0x50];
    /* 0x50 */ s16 state;
    /* 0x52 */ u16 timer;
} TimedSoundObject;

/* State and countdown for the slot-machine image animation. */
typedef struct MinigameImageAnimationObject {
    /* 0x00 */ u8 pad_00[0x5C];
    /* 0x5C */ s16 state;
    /* 0x5E */ u16 timer;
} MinigameImageAnimationObject;

/* Per-column scroll state and position for the minigame display children. */
typedef struct MinigameDisplayObjectsBody {
    /* 0x00 */ SlotMachineBody *parent;
    /* 0x04 */ s16 state;
    /* 0x06 */ u16 ticks;
    /* 0x08 */ s16 column;
    /* 0x0A */ s16 column_offset;
    /* 0x0C */ s16 step;
    /* 0x0E */ u16 scroll_offset;
} MinigameDisplayObjectsBody;

typedef struct MinigameGaugeBody {
    /* 0x00 */ SlotMachineBody *machine;
    /* 0x04 */ s16 state;
    /* 0x06 */ s16 timer;
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ u8 *mode_data;
} MinigameGaugeBody;

struct TakoChildNode;

/* Owner state of the three-target tako shuffle minigame (the body of the node initialize_tako_minigame
 * allocates and gives update_tako_minigame). */
typedef struct TakoMinigameState {
    /* 0x00 */ struct TakoChildNode *objects[3]; /* the three target nodes */
    /* 0x0C */ s16 state;
    /* 0x0E */ s16 timer;
    /* 0x10 */ s16 table_x;
    /* 0x12 */ s16 field_12;
    /* 0x14 */ s16 threshold;
    /* 0x16 */ u16 counter;
    /* 0x18 */ s16 table_y;
    /* 0x1A */ u16 flags;
} TakoMinigameState;

/* Body of a tako projectile. update_tako_target fills one from the target's timing table while the minigame
 * state's flag 0x1 is set, and create_tako_projectile copies it into a new node, the only one that installs
 * update_object_movement_proximity_reactions: phase 1 accelerates it along X; close to the player the minigame
 * counter decides between a deflection (3 to 5, two points) and a one-point hit (6 to 9), and a projectile that
 * gets past (X at or below 0x427FFFF) bursts instead. */
typedef struct TakoProjectileBody {
    /* 0x00 */ struct TakoChildBody *target; /* the target that threw it; the updater sets and clears the target's flags */
    /* 0x04 */ s32 velocity_x; /* added to the position's X in the flight phases (1 and 3); a deflection sets it to
                              * 0x180000 and a one-point hit hands it to the sparks */
    /* 0x08 */ s32 acceleration_x; /* added to velocity_x each phase-1 update */
    /* 0x0C */ s16 phase; /* 0 wind-up, 1 flight, 2 and 4 particle bursts, 3 flight after a deflection, 0xFF removal */
    /* 0x0E */ s16 timer; /* ticks left in the wind-up and burst phases */
    /* 0x10 */ u16 flags; /* 0x4: already deflected or hit */
} TakoProjectileBody;

/* Body of the two shrinking sprites a one-point hit leaves: update_object_movement_proximity_reactions creates them
 * and installs drift_and_shrink_reaction_effect, the only one to do so, which moves them by drift_x and keeps the
 * target's live-projectile flag set until they have shrunk away. */
typedef struct TakoHitSparkBody {
    /* 0x00 */ struct TakoChildBody *target; /* the target of the projectile that left them */
    /* 0x04 */ s32 drift_x; /* the projectile's velocity_x when it was hit, added to X each update */
} TakoHitSparkBody;

struct KeimaState;

/* Body of the race-track grid and marker sprites: initialize_race_track_interface allocates twelve
 * (allocate_flagged_object_node(0x136)), stores the race-track owner and installs run_timed_value_decrease,
 * which raises the sprite for 24 ticks once the owner's stage reaches 3 and puts it back when the stage is
 * below 3 again. */
typedef struct TimedValueDecreaseObject {
    /* 0x00 */ struct KeimaState *owner;
    /* 0x04 */ u8 pad_04[0x14];
    /* 0x18 */ s16 state;
    /* 0x1A */ u16 timer;
} TimedValueDecreaseObject;

/* Body of a betting-column object: update_betting_effect allocates the node (allocate_list_node(0x112, ...)),
 * stores the betting effect in `owner`, installs update_minigame_approach_motion and draws it with
 * project_sprite_chain.  The callback drops the column in, bobs it while `state` is 1/2 (0xF0 sways it by
 * `phase`) and withdraws it once the owner's +0x18 state reaches 2. */
typedef struct ApproachMotionObject {
    /* 0x00 */ s16 state;
    /* 0x02 */ u16 phase; /* sway phase for state 0xF0, 0..0x7F */
    /* 0x04 */ TownEffect *owner; /* betting effect that spawned the column */
} ApproachMotionObject;

/* initialize_minigame_display.c */
void initialize_minigame_display(SpritePartTexture *glyphs);

/* Object-pool callbacks: motion is the separate node +8 position record. */
void update_bouncing_pickup(minigame_pickup_source *pickup, ObjectPosition *motion, SpriteFrameState *sprite);
void update_bouncing_pickup_after_hit(BouncingPickupAfterHitObject *pickup, ObjectPosition *motion, SpriteFrameState *sprite);
void update_snowball_minigame_actor(TownCollectionActor *object, ObjectPosition *motion, SpriteFrameState *sprite);
void update_minigame_approach_motion(ApproachMotionObject *motion_state, ObjectPosition *motion);

void update_collection_cutscene_step(TownCollectionSequence *scene);

void create_minigame_display_objects(void);

/* Callback entry points. */
struct PairedIndicators;
s32 draw_depth_sorted_line_nodes(struct PairedIndicators *indicators);
void fade_falling_particle_until_done(u8 *effect, ObjectPosition *motion, SpriteFrameState *visual);
struct GymMeshWork;
struct LitMeshSprite;
void update_minigame_rise_decay(MinigameGaugeBody *cycle, ObjectPosition *unused_position, struct LitMeshSprite *sprite);
void rotate_gym_mesh_y(struct GymMeshWork *work, ObjectPosition *position, struct LitMeshSprite *sprite);
void rotate_gym_mesh_x(struct GymMeshWork *work, ObjectPosition *position, struct LitMeshSprite *sprite);
void tick_scene_value_text(TownCollectionText *message);
void tick_summed_scene_value_text(TownCollectionText *text);
void tick_timed_sound(TimedSoundObject *object);
struct GymSpriteObject;
void update_linked_four_column_number(struct GymSpriteObject *sprite_object);
void update_minigame_image_animation(MinigameImageAnimationObject *anim);
void update_minigame_scroll(MinigameDisplayObjectsBody *scroll);
void update_tako_minigame(TakoMinigameState *minigame);
void run_timed_value_decrease(TimedValueDecreaseObject *sequence, ObjectPosition *position);

/* initialize_casino_minigame.c: the casino image (town +0x79D800) loads at 0x80020000. */
s32 initialize_casino_minigame(void);
/* Update callbacks it installs; their definitions take file-local views. */
void update_betting_effect(TownEffect *effect);
void update_minigame_transition(MinigameTransitionObject *digit, ObjectPosition *position, LitMeshSprite *display);
/* Mode-three record setup (town/scene/configure_set_mode_n_d.c) as the minigame constructors call it. */
#include "town/data.h"
extern RECT casino_palette_rect_init;   /* initializer of the casino palette rectangle (112, 449, 48, 1) */
extern SpritePartTexture casino_banner_glyph_buffer[];
extern CollisionBounds casino_main_model_bounds[]; /* bounds of the betting model's scene node */
extern CollisionBounds casino_digit_bounds[];
extern s32 casino_digit_source_ids[];            /* payout digit mesh ids */
struct KeimaPathActor;

struct KeimaPathActor;
void update_directional_record(struct KeimaPathActor *orientation, struct KeimaPathActor *state_ptr, SpriteFrameState *sprite);

/* Functions and data declared for other files. */
void create_timed_sound(s16 timer);
void draw_scrolling_column(s16 column, s16 tile_index, s16 scroll_y);

s32 draw_translucent_gradient_line_list(TownCollectionLine *first_entry);

struct ObjectStatePositionObject;
void update_proximity_triggered_object(struct ObjectStatePositionObject *self, ObjectPosition *position, struct LitMeshSprite *mesh_sprite);

void create_tako_projectile(TakoProjectileBody *init_data, s32 pos_y, s32 unused_effect_arg);
s32 initialize_mole_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);

struct EffectPhaseTimer16;
void create_eight_linked_scene_sprites(struct TownCollectionSequence *owner);
void create_rotating_layered_line_cage(struct TownCollectionSequence *effect);
void load_race_track_resource(void);
void load_town_resource(void);
void load_minigame_module(void);
void update_motion_spawn_particles(struct EffectPhaseTimer16 *effect, ObjectPosition *motion, SpriteFrameState *sprite_data);

/* The callers pass four arguments to each of these, but none is used. */
s32 initialize_tako_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);
s32 initialize_snowball_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);
s32 initialize_gym_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);

extern u8 snowball_actor_jump_animation[];
/* Placed copies of fall_to_ground_height in the minigame images, installed by address. */
void D_80022C2C(s32 unused, ObjectPosition *position);
void gym_object_state_address(s32 unused, ObjectPosition *position);
struct TownPlayerRecord;
void update_gym_lane_selection(struct TownPlayerRecord *unused, EntityRec *object);
extern u8 mogura_horizontal_frames[];
extern u8 mogura_vertical_frames[];

extern TownRewardValues pickup_denomination_reward_units;
/* Three text addresses, one per column, that initialize_mole_minigame copies and stores into its column text
 * sprites (refresh_mogura_counter_text writes the counters' digits into the second table's texts). */
typedef struct MoleColumnTexts {
    char *texts[3];
} MoleColumnTexts;

extern MoleColumnTexts mogura_counter_label_texts;
extern TownRewardValues bouncing_pickup_after_hit_reward_units;

void D_8002017C(SceneTileObject *);
void D_80020260(SceneTileObject *);
void D_80020360(SceneTileObject *);
void D_80020468(struct SceneTileObject *);
struct KeimaSelectionMenu;
void D_80020900(struct KeimaSelectionMenu *);
void D_800218E4(struct KeimaState *);
void D_800223E8(MinigameTextValueObject *);
void D_8002241C(struct TownCollectionLine *);
void D_80022454(struct TownCollectionLine *);
void D_80022698(struct SnowballTargetBody *, ObjectPosition *, SpriteFrameState *);
void D_80022768(SlotMachineBody *, struct ObjectPosition *);
void D_80022B80(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_80022F60(struct GymState *);
struct KeimaExitState;
void D_80022FD8(struct KeimaExitState *);
void D_80023260(struct KeimaPathActor *, ObjectPosition *, SpriteFrameState *);
void D_80023404(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_80023A00(struct KeimaPathActor *, ObjectPosition *, SpriteFrameState *);
void D_80023C80(SceneTileObject *);
void D_80023DE0(MinigameGaugeBody *, ObjectPosition *, struct LitMeshSprite *);
void D_80023EB0(struct PairedIndicators *);
void D_80024070(GymSpriteObject *);
void D_800240B0(struct GymPhaseSpriteBody *, struct ObjectPosition *, SpriteFrameState *);
void D_80024334(struct IndicatorChild *, ObjectPosition *, SpriteFrameState *);
void D_800243D8(MoleGameController *);
void D_80024954(struct TownTextSpriteInit *);
void D_800249A0(TownTextSpriteInit *);
void D_80024A30(struct SceneTileObject *, s32, s32, s32);
struct TakoChildBody;
void D_8002582C(struct TakoChildBody *, ObjectPosition *, SpriteFrameState *);
void D_80025BC8(TakoMinigameState *);
void D_8002614C(struct TakoProjectileBody *, struct ObjectPosition *, struct SpriteFrameState *);
void D_80026B78(TakoLabelBody *);
void D_80026BC4(TextEntryObject *);
void D_80026C54(SceneTileObject *);
extern ObjectNodeHeader *race_track_payout_widget;

/* Scale tables read along the minigame movement path. */
typedef struct HalfTable {
    u16 value[6];
} HalfTable;

struct KeimaFadeState;
void D_80022514(struct KeimaFadeState *);
extern u8 snowball_target_rebound_frames_a[0x28];
extern u8 snowball_target_rebound_frames_b[0x68];
extern u8 snowball_target_terminal_hit_frames[0x40];
extern u8 snowball_target_finish_frames_a[0x28];
extern u8 snowball_target_finish_frames_b[0x28];
extern HalfTable mogura_hit_scale_x_table;
extern HalfTable mogura_hit_scale_y_table;

struct TownCollectionLine;

/* Linked copy of draw_translucent_gradient_line_list. */
s32 D_8002222C(struct TownCollectionLine *);

/* TakoProjectileBody.phase. */
enum TakoProjectilePhase {
    TAKO_SHOT_WIND_UP = 0, /* wind-up */
    TAKO_SHOT_FLIGHT = 1, /* flight */
    TAKO_SHOT_BURST = 2, /* burst */
    TAKO_SHOT_DEFLECTED = 3, /* flight after a deflection */
    TAKO_SHOT_DEFLECTED_BURST = 4, /* its burst */
    TAKO_SHOT_REMOVE = 0xFF, /* removal */
};

#endif
