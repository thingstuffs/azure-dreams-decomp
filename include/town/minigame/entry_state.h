#ifndef TOWN_MINIGAME_ENTRY_STATE_H
#define TOWN_MINIGAME_ENTRY_STATE_H

struct ObjectPosition;
struct ObjectNodeHeader;
struct MinigameProgressPair16;

/* Race-track owner: the body of the node initialize_race_track_interface allocates and gives
 * update_race_track_minigame. Each path actor keeps a backlink to it, and the player's node body
 * (TownPlayerRecord.course, the scene object anchor's own body) points at it. */
typedef struct KeimaState {
    struct ObjectPosition *rec[4];              /* 0x00 */
    short *angle[4];                  /* 0x10: angle[0] = base record + 0x10, angle[i] = the node record's facing */
    struct ObjectNodeHeader *node[3];      /* 0x20: the node of ball i+1 (rec[i + 1]); angle[3] ends at 0x20 */
    unsigned short stage;   /* 0x2C */
    unsigned short timer;  /* 0x2E: stage timer: the initializer sets 0x2D and the stages reload and count it; the player's camera swings from it in stages 1 and 2 */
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
void advance_path_waypoint(struct ObjectPosition *bounds_data, struct MinigameProgressPair16 *progress);
void fill_eligible_negative_slots(KeimaState *record, struct MinigameProgressPair16 *progress, short new_value);

typedef struct WaypointBounds {
    short x;
    short y;
    short width;
    short height;
} WaypointBounds;

extern WaypointBounds minigame_path_waypoints[14];

#endif
