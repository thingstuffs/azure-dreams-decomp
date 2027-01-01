#ifndef TOWN_MINIGAME_H
#define TOWN_MINIGAME_H
struct SpriteFrameState;
struct ObjectPosition;
#include "town/minigame/object.h"
#include "town/minigame/tako_child_body.h"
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

/* SlotPayoutBody.state, in both programs: a coin that the slot machine pays out. The player takes it from SLOT_COIN_SETTLES on. */
enum SlotCoinState {
    SLOT_COIN_FALLS = 0,
    SLOT_COIN_BOUNCES_AWAY = 1, /* away from the machine, jumping */
    SLOT_COIN_SETTLES = 2, /* on the spot */
    SLOT_COIN_LIES = 3,
    SLOT_COIN_BLINKS = 4,
    SLOT_COIN_GONE = 255, /* taken or lost */
};

/* Body of a timed-sound node, created by create_timed_sound behind the node header. */
typedef struct TimedSoundObject {
    /* PAD: Bytes 0x00-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    /* 0x00 */ u8 pad_00[0x50];
    /* 0x50 */ s16 state;
    /* 0x52 */ s16 timer;
} TimedSoundObject;

/* TimedSoundObject.state */
enum TakoTimedSoundState {
    TAKO_SOUND_START = 0,
    TAKO_SOUND_PLAYING = 1,
};

/* The slot machine's jackpot effect cycles two rows of palette colors for 120 updates. */
typedef struct MinigameImageAnimationObject {
    /* PAD: Bytes 0x00-0x5B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    /* 0x00 */ u8 pad_00[0x5C];
    /* 0x5C */ s16 state;
    /* 0x5E */ s16 timer;
} MinigameImageAnimationObject;

/* MinigameImageAnimationObject.state controls the slot jackpot palette cycle. */
enum JackpotState {
    JACKPOT_START = 0, /* Start the 120-tick cycle and draw its first frame */
    JACKPOT_CYCLE = 1, /* Alternate palettes and rotate image strips until the timer expires */
};

/* The order of the two strips of the jackpot sign, timer % 3. */
enum SlotStripPhase {
    SLOT_STRIPS_LAST_FIRST = 0, /* Put strip three at the left and strips one and two beside it */
    SLOT_STRIPS_FIRST_LAST = 1, /* Put strips two and three at the left and strip one at the right */
    SLOT_STRIPS_ORIGINAL = 2, /* Upload all three strips in their original order */
    SLOT_STRIP_PHASE_COUNT = 3, /* Cycle through the three arrangements using the countdown remainder */
};

struct KeimaState;

/* KeimaGallopMotion.state in update_race_gallop_y_motion */
enum KeimaSlideState {
    KEIMA_SLIDE_WAIT_GALLOP = 0,
    KEIMA_SLIDE_MOVE = 1,
    KEIMA_SLIDE_WAIT_RESET = 2,
};

/* Race startup stores the owner here for eight meshes and four sprites.
 * The installed keima_sprite_callback has no definition in this source. */
typedef struct KeimaGallopMotion {
    /* 0x00 */ struct KeimaState *owner;
    /* 0x04 */ u8 pad_04[0x14];
    /* 0x18 */ s16 state;
    /* 0x1A */ s16 timer;
} KeimaGallopMotion;

/* initialize_minigame_display.c */
void create_minigame_display(SpritePartTexture *glyphs);

/* Object-pool callbacks: motion is the separate node +8 position record. */
void update_bouncing_pickup(BettingCoin *pickup, ObjectPosition *position, SpriteFrameState *sprite);
void update_slot_payout_coin(SlotPayoutBody *pickup, ObjectPosition *position, SpriteFrameState *sprite);
void update_snowball_minigame_actor(TownCollectionActor *actor, ObjectPosition *position, SpriteFrameState *sprite);
void animate_wheel_sign(BettingSign *sign, ObjectPosition *motion);

void update_snowball_minigame(TownCollectionSequence *scene);

void create_slot_machine_objects(void);

/* Callback entry points. */
struct PairedIndicators;
s32 draw_depth_sorted_line_nodes(struct PairedIndicators *indicators, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite);
void update_tinted_animated_particle(void *effect, ObjectPosition *position, SpriteFrameState *sprite);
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
void update_race_gallop_y_motion(KeimaGallopMotion *sequence, ObjectPosition *position);

/* initialize_casino_minigame.c: the casino image (town +0x79D800) loads at 0x80020000. */
s32 create_casino_minigame(void);
/* Update callbacks that it installs. */
void update_wheel_betting_round(BettingGame *game);
void update_wheel_bet_field(BettingPanel *panel, ObjectPosition *position, LitMeshSprite *display);
/* Casino banner glyph buffer, wheel and panel collision bounds, and mesh IDs for the betting panels. */
#include "town/data.h"
extern SpritePartTexture casino_banner_glyph_buffer[];
extern CollisionBounds casino_main_model_bounds[]; /* bounds of the betting model's scene node */
extern CollisionBounds casino_field_bounds[];
extern s32 casino_field_mesh_ids[];            /* mesh ids of the wheel bet fields */
struct KeimaPathActor;

struct KeimaPathActor;
void update_racer_sprite_direction(struct KeimaPathActor *orientation, struct KeimaPathActor *actor,
                                   SpriteFrameState *sprite);

/* Shared minigame effects, object updates and module loaders. */
void create_timed_sound(s16 timer);
void draw_scrolling_column(s16 column, s16 tile_index, s16 scroll_y);

struct TurningMeshBody;
void update_turning_mesh_and_move_player(struct TurningMeshBody *object, ObjectPosition *position,
                                         struct LitMeshSprite *mesh_sprite);

void create_tako_projectile(TakoProjectileBody *init_data, s32 pos_y, s32 unused_effect_arg);
s32 create_mole_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);

/* Effect state number and timer; these two halves are not a coordinate pair. */
typedef struct EffectPhaseTimer16 {
    short state;
    short timer;
} EffectPhaseTimer16;

void create_snowball_targets(struct TownCollectionSequence *owner);
void create_rotating_layered_line_cage(struct TownCollectionSequence *effect);
void load_race_track_resource(void);
void load_casino_module(void);
void load_minigame_module(void);
/* The town copy of retire_finished_sprite_effect: it plays the animation once and then removes the node. */
void retire_finished_town_sprite_effect(void *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_pool_cleaning_effect(struct EffectPhaseTimer16 *effect, ObjectPosition *motion,
                                 SpriteFrameState *effect_sprite);

/* The callers pass four arguments to each of these, but none is used. */
s32 create_tako_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);
s32 create_snowball_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);
s32 create_gym_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3);

extern u8 snowball_actor_jump_animation[];
struct TownPlayerRecord;
void update_gym_lane_selection(struct TownPlayerRecord *unused, ObjectPosition *position);
extern u8 mogura_horizontal_frames[];
extern u8 mogura_vertical_frames[];

/* The texts of the three columns in both mole games, once for the headings and once for the counters: score, moles
 * that came up, and spawns left. The counters write their digits into the texts of the second table. */
typedef struct MoleColumnTexts {
    char *texts[3];
} MoleColumnTexts;

extern MoleColumnTexts mogura_counter_label_texts;

struct KeimaSelectionMenu;
struct TextGlyphBody;
struct ObjectPosition;
struct SpriteFrameState;
void format_pickup_reward_total(struct TextGlyphBody *text_value, struct ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite);
void update_snowball_target(struct SnowballTargetBody *, ObjectPosition *, SpriteFrameState *);
struct KeimaExitState;
void format_race_track_time_text(struct KeimaExitState *);
void update_keima_view_actor_facing_and_frames(struct KeimaPathActor *, ObjectPosition *, SpriteFrameState *);
void animate_slot_lever(SlotGaugeBody *, ObjectPosition *, struct LitMeshSprite *);
void update_slot_pay_line_indicators(struct PairedIndicators *indicators, struct ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite);
struct TakoChildBody;
void update_tako_target(struct TakoChildBody *, ObjectPosition *, SpriteFrameState *);
void update_tako_minigame(TakoMinigameState *);
extern ObjectNodeHeader *race_track_payout_widget;

struct KeimaFadeState;
void update_timed_color_fade(struct KeimaFadeState *effect, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite);
extern u8 snowball_target_rebound_frames_a[0x28];
extern u8 snowball_target_rebound_frames_b[0x68];
extern u8 snowball_target_terminal_hit_frames[0x40];
extern u8 snowball_target_finish_frames_a[0x28];
extern u8 snowball_target_finish_frames_b[0x28];

struct TownCollectionLine;

/* Linked copy of draw_translucent_gradient_line_list. */
s32 draw_translucent_gradient_line_list(struct TownCollectionLine *, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *unused_sprite);

extern const u8 slot_machine_empty_interaction_script[];
void count_down_then_remove_glyph(struct TextGlyphBody *object);

struct GymTimerBody;
void old_gym_count_up(struct GymTimerBody *body);

/* The mole counter column selects the label, value and backdrop for one statistic. */
enum MoleColumn {
    MOLE_COLUMN_HITS = 0, /* Show the number of moles hit */
    MOLE_COLUMN_EMERGED = 1, /* Show how many moles have surfaced */
    MOLE_COLUMN_REMAINING = 2, /* Show how many spawns remain in the regular round */
};

#define JACKPOT_STRIP_WIDTH 16 /* VRAM words in one strip */

/* RECT.w counts palette colors in each jackpot image transfer. */
enum JackpotPaletteWidth {
    JACKPOT_PAIR_COLORS = 0x20, /* Save the flashing pair or reload two adjacent strips when rotating the sign */
    JACKPOT_TRIO_COLORS = 0x30, /* Save or restore all three strips in the original order */
};

#endif
