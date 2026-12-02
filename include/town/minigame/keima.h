#ifndef TOWN_MINIGAME_KEIMA_H
#define TOWN_MINIGAME_KEIMA_H

#include "common.h"
#include "shared/entity.h"
#include "shared/minigame_body.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"


/* Race-track owner: the body of the node initialize_race_track_interface allocates and gives
 * update_race_track_minigame. Each path actor keeps a backlink to it, and the player's node body
 * (TownPlayerRecord.course, the scene object anchor's own body) points at it. */
typedef struct KeimaState {
    ObjectPosition *rec[4];              /* 0x00 */
    s16 *angle[4];                  /* 0x10: angle[0] = base record + 0x10, angle[i] = the node record's facing */
    ObjectNodeHeader *node[3];      /* 0x20: the node of ball i+1 (rec[i + 1]); angle[3] ends at 0x20 */
    u16 stage;   /* 0x2C */
    u16 timer;  /* 0x2E: stage timer: the initializer sets 0x2D and the stages reload and count it; the player's camera swings from it in stages 1 and 2 */
    s16 times[5];                   /* 0x30: [0..3] the lap times, [4] the best time. Stage 0 clears the four lap
                                     * times; update_player_minigame_motion counts the current lap up (held at 30000)
                                     * and stores a finished lap that beats the saved best in [4]; the initializer
                                     * copies the saved best into [4] and gives each of the five to a text widget */
    u16 flags;                      /* 0x3A */
    s16 runner_zone[4];             /* 0x3C: course zone each runner is in ([0] the player, [lane] a path actor), kept
                                     * by resolve_actor_zone_collisions; zones 2 and 6 change the runner's ground test */
    s16 first_finisher;
    s16 second_finisher;
    u16 result_angle_z;
    u16 result_scale;
} KeimaState;

typedef union KeimaHalf { s16 s; u16 u; } KeimaHalf;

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
    u16 effect_period;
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
    KeimaHalf state;
    u16 path_ticks;
    s16 waypoint_index;
    u16 turn_bias;
    s16 sprite_direction;
    s16 path_index;
    s16 lane;
    u8 pad_26[4];
    KeimaHalf facing;
} KeimaPathActor;

extern KeimaPath town_minigame_path_records[];
s32 initialize_race_track_interface(void);
void update_race_track_minigame(KeimaState *game);
s32 resolve_actor_zone_collisions(ObjectPosition *actor, s16 *zone_id, s32 *offset_x, s32 *offset_y);
void update_path_following_actor(KeimaPathActor *actor, ObjectPosition *motion, SpriteFrameState *sprite);

/* Fade records watch their owning minigame controller's completion bit. */
typedef struct KeimaFadeState {
    KeimaHalf phase;
    u16 pad_02;
    KeimaState *owner;
    s32 color;
} KeimaFadeState;

typedef struct KeimaExitState {
    s16 phase;
    u8 pad_02[10];
    KeimaState *owner;
} KeimaExitState;

void fade_completed_race_track_color(KeimaFadeState *effect);
void remove_completed_race_track_object(KeimaExitState *effect);

void update_directional_record(KeimaPathActor *orientation, KeimaPathActor *state_ptr, SpriteFrameState *record);

extern u8 path_actor_direction_frames[];
extern u8 keima_sprite_callback[];
extern u8 D_80083220[];
extern u8 race_track_step_format[];
extern u8 race_track_ticket_label[];
extern u8 race_track_payout_grid_heading_message[];
extern s16 D_8002430A[];
/* One time readout's text: copied from race_track_decimal_text_template, ended at its last byte. */
typedef struct RaceTrackTimeText {
    s8 chars[8];
} RaceTrackTimeText;

typedef struct {
    s32 v[8];
} RaceTrackSpriteFrames;

extern RaceTrackSpriteFrames race_track_grid_mesh_indices[];
extern RaceTrackTimeText race_track_time_text_buffers[];
extern RaceTrackTimeText race_track_decimal_text_template[];

typedef struct Palette {
    s32 value[5];
} Palette;

typedef struct {
    s32 v[5];
} Word5;

extern Word5 race_track_time_row_labels[];
extern Palette race_track_result_sprite_sources;

/* Word groups copied into the betting display. */
typedef struct {
    s32 words[4];
} WordBlock4;

typedef struct {
    s32 words[6];
} WordBlock6;

extern WordBlock4 race_track_runner_header_labels;
extern WordBlock6 race_track_payout_cell_text_buffers;

#endif
