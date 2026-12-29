#ifndef TOWN_MINIGAME_KEIMA_H
#define TOWN_MINIGAME_KEIMA_H

#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/entity.h"
#include "shared/minigame_body.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"


#include "town/minigame/entry_state.h"

/* Local entry points for the shared text and tile creators. */
struct MenuLineBody;
struct TextGlyphBody;
void func_800201C8(void *callback, struct TextGlyphBody *label);
void func_8002025C(void *callback, const struct MenuLineBody *tile);

/* Body of the selection node allocated by baken_uriba. The ticket text,
 * grid tiles and row highlight keep this body as their owner. */
/* KeimaSelectionMenu.state */
enum KeimaMenuState {
    KEIMA_MENU_OPEN = 0,
    KEIMA_MENU_CHOOSE_BET = 1,
    KEIMA_MENU_WAIT_SCRIPT = 2, /* until resident bit 0x592 is cleared from outside and the repeat time of the buttons is over */
    KEIMA_MENU_CHOOSE_AMOUNT = 3,
    KEIMA_MENU_CLOSE = 0x100,
    KEIMA_MENU_REMOVE = 0x101,
    KEIMA_MENU_BACK = 0x200, /* from the amount to the bet */
};

typedef struct KeimaSelectionMenu {
    s16 state;
    s16 timer;
    u16 flags; /* bit 15 closes the attached text and tiles */
    s16 selection;
    s16 quantity;
} KeimaSelectionMenu;

/* KeimaSelectionMenu.flags signals the attached betting menu widgets. */
enum KeimaMenuFlag {
    KEIMA_MENU_DISMISS = 0x8000, /* Retire the labels and highlight and begin fading the betting panel */
};

void update_race_track_bet_menu(KeimaSelectionMenu *menu);

typedef struct {
    u8 *labels[6];
} KeimaOptionLabels;

/* The two indices into keima_payout_factors of one ticket option; the payout multiplies both factors. */
typedef struct {
    s16 first;
    s16 second;
} KeimaFactorPair;

extern KeimaOptionLabels race_track_pair_bet_option_labels;

/* The table cursor advances eight bytes. The former +0E flag access is
 * the following waypoint's +6, not a sixteen-byte waypoint. */
/* KeimaPathPoint.flags */
enum KeimaPointFlag {
    KEIMA_POINT_FASTER = 1, /* below a speed of 16 the runner gains 2 on each update */
    KEIMA_POINT_SPURT = 2, /* up to a speed of 32 it gains 8 at each period of its path, with dust */
    KEIMA_POINT_JUMP = 4, /* the runner jumps when it reaches the point */
    KEIMA_POINT_ALONG_X = 8, /* the point is reached along X, the runner steers to its Y; otherwise the other way round */
    KEIMA_POINT_FORWARD = 0x10, /* the coordinate grows on the way to the point */
    KEIMA_POINT_CHANCE = 0x20, /* gives or takes the spurt of the next point by chance */
};

typedef struct KeimaPathPoint {
    s16 x;
    s16 y;
    s16 heading;
    u16 flags;
} KeimaPathPoint;

typedef struct KeimaPath {
    KeimaPathPoint *points;
    s16 unk_04;
    s16 effect_period;
    s16 turn_limit;
    s16 pad_0A;
} KeimaPath;

/* KeimaPathActor, below, is the body of a runner node; update_path_following_actor passes its progress to
 * advance_path_waypoint. */
/* KeimaPathActor.state of the three runners. */
enum KeimaRunnerState {
    KEIMA_RUNNER_BEGIN = 0,
    KEIMA_RUNNER_SET_FRAMES = 1,
    KEIMA_RUNNER_STAND = 2,
    KEIMA_RUNNER_SET_VIEW = 3, /* new frames for the view, then STAND */
    KEIMA_RUNNER_RUN = 0x100,
    KEIMA_RUNNER_FINISHED = 0x101, /* does nothing, and no routine sets it: the runners keep KEIMA_RUNNER_RUN */
};

/* Each runner steers through fifteen points, independently of the lap checkpoints. */
#define KEIMA_PATH_POINTS 15
#define KEIMA_SPURT_LIMIT WORLD_UNITS(32)
#define KEIMA_FASTER_LIMIT WORLD_UNITS(16)
#define KEIMA_STEER_DISTANCE 5
#define KEIMA_TURN_STEP 0x20
#define KEIMA_MAX_TURN_BIAS 9
#define KEIMA_DUST_BIAS 6
#define KEIMA_HIGH_PROBE_Z WORLD_UNITS(-512)

/* KeimaPathActor.flags. Set at or above the surface, cleared when snapped back to it. */
#define KEIMA_LANDING_DUST 1

typedef struct KeimaPathActor {
    KeimaState *owner;
    s32 speed;
    s32 flags;
    s32 impulse_x;
    s32 impulse_y;
    MinigameProgressPair16 progress; /* completed laps and current course rectangle */
    s16 state;
    u16 path_ticks;
    s16 waypoint_index;
    s16 turn_bias;
    s16 sprite_direction;
    s16 path_index;
    s16 lane;
    u8 pad_26[4];
    s16 facing;
} KeimaPathActor;

/* The node of a path actor: the header and the body behind it. */
typedef struct KeimaPathActorNode {
    ObjectNodeHeader header;
    KeimaPathActor body;
} KeimaPathActorNode;

extern KeimaPath town_minigame_path_records[];

/* The course wraps at 16 zones. A nonnegative link selects a box. */
typedef struct RaceTrackZone {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    s16 box_index;
    s16 kind;
} RaceTrackZone;

typedef RECT RaceTrackBox;

extern RaceTrackZone race_track_collision_zones[16];
extern RaceTrackBox race_track_linked_boxes[];

s32 start_race_track_minigame(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void update_race_track_minigame(KeimaState *game);
s32 resolve_actor_zone_collisions(ObjectPosition *runner_motion, s16 *zone_id, s32 *impulse_x, s32 *impulse_y);
void update_path_following_actor(KeimaPathActor *actor, ObjectPosition *motion, SpriteFrameState *sprite);

/* fade_completed_race_track_color fades the panel out when the owner sets KEIMA_CLOSE_DISPLAYS.
 * advance_timed_color_fade fades in, waits and fades out on a timer. */
typedef struct KeimaFadeState {
    s16 phase;
    u16 delay;
    KeimaState *owner;
    s32 color;
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    s16 tpage_mode;
    s16 flags;
    u8 pad_18[0x10];
} KeimaFadeState;

/* Text labels and time readouts share the body copied by func_8002108C. */
typedef struct KeimaExitState {
    s16 phase;
    u16 pad_02;
    char *text;
    s16 *time;
    KeimaState *owner;
    s32 color;
    s16 x;
    s16 y;
    s16 blend_mode;
    s16 clut;
    s16 flags;
    u8 pad_1E[0x12];
} KeimaExitState;

void func_8002108C(void (*update)(KeimaExitState *), const KeimaExitState *label);
/* Both panel types are copied by this creator. The callback selects the body it receives. */
void func_80021120(void *update, const void *panel);

void fade_completed_race_track_color(KeimaFadeState *effect);
void remove_completed_race_track_object(KeimaExitState *effect);


extern u8 path_actor_direction_frames[];
void keima_sprite_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern const char race_track_step_format[];
extern u8 race_track_ticket_label[];
extern u8 race_track_payout_grid_heading_message[];
extern s16 race_betting_grid_row_factors[];
/* One time readout's text: copied from race_track_decimal_text_template, ended at its last byte. */
typedef struct RaceTrackTimeText {
    char chars[8];
} RaceTrackTimeText;

extern RaceTrackTimeText race_track_time_text_buffers[];
extern RaceTrackTimeText race_track_decimal_text_template[];

/* Copied to characters 1 through 7 of an eight-byte time readout. */
extern char race_track_time_overflow_text[7];

typedef struct KeimaResultSpriteSources {
    void *source[5];
} KeimaResultSpriteSources;

typedef struct {
    char *labels[5];
} RaceTrackTimeLabels;

extern RaceTrackTimeLabels race_track_time_row_labels[];
extern KeimaResultSpriteSources race_track_result_sprite_sources;

/* The betting grid copies the four headings and formats the six payout cells in place. */
typedef struct {
    u8 *labels[4];
} KeimaGridHeadings;

typedef struct {
    char *buffers[6];
} KeimaPayoutBuffers;

extern KeimaGridHeadings race_track_runner_header_labels;
extern KeimaPayoutBuffers race_track_payout_cell_text_buffers;

void func_80023DA0(KeimaState *owner);

#endif
