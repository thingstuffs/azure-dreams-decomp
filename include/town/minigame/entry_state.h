#ifndef TOWN_MINIGAME_ENTRY_STATE_H
#define TOWN_MINIGAME_ENTRY_STATE_H

struct ObjectPosition;
struct KeimaPathActorNode;
struct MinigameProgressPair16;

/* KeimaState.flags */
#define KEIMA_CLOSE_DISPLAYS 0x8000

/* KeimaState.stage */
enum KeimaRaceStage {
    KEIMA_RACE_LINE_UP = 0,
    KEIMA_RACE_WAIT = 1,
    KEIMA_RACE_SET_OFF = 2, /* dust from the eighteenth tick on */
    KEIMA_RACE_GALLOP = 3, /* side by side */
    KEIMA_RACE_RACE = 4, /* until two runners have finished */
    KEIMA_RACE_RESULT_TURNS = 5,
    KEIMA_RACE_RESULT_GROWS = 6, /* the prize is counted into the money during this stage and the next two */
    KEIMA_RACE_RESULT_SETTLES = 7,
    KEIMA_RACE_RESULT_STANDS = 8,
    KEIMA_RACE_RESULT_STAYS = 9,
    KEIMA_RACE_LEAVE = 10
};

/* TownPlayerRecord.ride_decision_or_race_phase on the race track */
enum KeimaPlayerState {
    KEIMA_PLAYER_STANDS = 0,
    KEIMA_PLAYER_SETS_OFF = 1, /* the camera swings round in this state and the next */
    KEIMA_PLAYER_GALLOPS = 2,
    KEIMA_PLAYER_RACES = 3, /* the pad steers */
    KEIMA_PLAYER_LEAVES = 4
};

/* Race-track owner: the body of the node start_race_track_minigame allocates and gives
 * update_race_track_minigame. Each path actor keeps a backlink to it, and the player's node body
 * (TownPlayerRecord.course, the scene object anchor's own body) points at it. */
typedef struct KeimaState {
    struct ObjectPosition *runner_positions[4];              /* 0x00 */
    short *angle[4];                  /* 0x10: angle[0] = base record + 0x10, angle[i] = the node record's facing */
    struct KeimaPathActorNode *node[3];    /* 0x20: the node of runner i+1 (runner_positions[i + 1]); angle[3] ends at 0x20 */
    unsigned short stage;   /* 0x2C: enum KeimaRaceStage */
    unsigned short timer;  /* 0x2E: stage timer: the initializer sets 0x2D and the stages reload and count it; the player's camera swings from it in race stages 2 and 3 */
    short times[5];                   /* 0x30: [0..3] the lap times, [4] the best time. Stage 0 clears the four lap
                                     * times; update_player_minigame_motion counts the current lap up (held at 30000)
                                     * and stores a finished lap that beats the saved best in [4]; the initializer
                                     * copies the saved best into [4] and gives each of the five to a text widget */
    unsigned short flags;                      /* 0x3A */
    short runner_zone[4];             /* 0x3C: course zone each runner is in ([0] the player, [lane] a path actor), kept
                                     * by resolve_actor_zone_collisions; zones 2 and 6 change the runner's ground test */
    short finishers[2];
    unsigned short result_angle_z;
    unsigned short result_scale;
} KeimaState;

/* KeimaState.times holds the timed laps followed by the best lap. */
enum KeimaRaceLimit {
    KEIMA_LAPS = 4,
    KEIMA_LAP_TIME_CAP = 30000, /* Freeze the lap timer here and show the overflow text */
};

/* The entries of KeimaState.times. */
#define KEIMA_BEST_LAP_TIME 4 /* The slot of the best lap, after the slots of the laps */
void advance_path_waypoint(struct ObjectPosition *position, struct MinigameProgressPair16 *progress);
void record_race_track_finisher_after_four_laps(KeimaState *course, struct MinigameProgressPair16 *progress,
                                                short lane);

typedef struct WaypointBounds {
    short x;
    short y;
    short width;
    short height;
} WaypointBounds;

extern WaypointBounds minigame_path_waypoints[14];

/* KeimaState uses a common runner index for positions, angles, zones and finishing order. */
enum KeimaLane {
    KEIMA_PLAYER_LANE = 0, /* Reserve the first runner slot for the player and the others for path actors */
    KEIMA_FIRST_PATH_LANE = 1, /* Start the path runners after the player when checking track collisions */
};

#endif
