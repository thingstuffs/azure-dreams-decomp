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
struct SceneTileObject;
struct TownTextSpriteInit;
void func_800201C8(void *callback, struct TownTextSpriteInit *label);
void func_8002025C(void *callback, const struct SceneTileObject *tile);

/* Body of the selection node allocated by baken_uriba. The ticket text,
 * grid tiles and row highlight keep this body as their owner. */
typedef struct KeimaSelectionMenu {
    s16 state;
    s16 timer;
    u16 flags; /* bit 15 closes the attached text and tiles */
    s16 selection;
    s16 quantity;
} KeimaSelectionMenu;

void update_race_track_selection_menu(KeimaSelectionMenu *menu);

/* Each ticket option selects two indices into keima_payout_factors. */
typedef struct {
    u8 *labels[6];
} KeimaOptionLabels;

typedef struct {
    s16 first;
    s16 second;
} KeimaFactorPair;

typedef struct {
    KeimaFactorPair pair[6];
} KeimaFactorTable;

extern KeimaOptionLabels race_track_pair_bet_option_labels;
extern KeimaFactorTable race_track_pair_bet_factor_indices;

/* The table cursor advances eight bytes. The former +0E flag access is
 * the following waypoint's +6, not a sixteen-byte waypoint. */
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

/* Body installed with D_80023260 at node+20 by the interface initializer.
 * +14/+16 are the cycle count/index passed to advance_path_waypoint. */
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

s32 initialize_race_track_interface(void);
void update_race_track_minigame(KeimaState *game);
s32 resolve_actor_zone_collisions(ObjectPosition *actor, s16 *zone_id, s32 *offset_x, s32 *offset_y);
void update_path_following_actor(KeimaPathActor *actor, ObjectPosition *motion, SpriteFrameState *sprite);

/* Fade records watch their owning minigame controller's completion bit. */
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
    s16 *value;
    KeimaState *owner;
    s32 color;
    s16 x;
    s16 y;
    s16 scale_y;
    s16 scale_x;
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
extern u8 race_track_step_format[];
extern u8 race_track_ticket_label[];
extern u8 race_track_payout_grid_heading_message[];
extern s16 race_betting_grid_row_factors[];
/* One time readout's text: copied from race_track_decimal_text_template, ended at its last byte. */
typedef struct RaceTrackTimeText {
    char chars[8];
} RaceTrackTimeText;

typedef struct {
    s32 v[8];
} RaceTrackSpriteFrames;

extern RaceTrackSpriteFrames race_track_grid_mesh_indices[];
extern RaceTrackTimeText race_track_time_text_buffers[];
extern RaceTrackTimeText race_track_decimal_text_template[];

/* Copied to characters 1 through 7 of an eight-byte time readout. */
extern char race_track_time_overflow_text[7];

typedef struct Palette {
    void *source[5];
} Palette;

typedef struct {
    char *labels[5];
} RaceTrackTimeLabels;

extern RaceTrackTimeLabels race_track_time_row_labels[];
extern Palette race_track_result_sprite_sources;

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
