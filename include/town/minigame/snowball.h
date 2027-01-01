#ifndef TOWN_MINIGAME_SNOWBALL_H
#define TOWN_MINIGAME_SNOWBALL_H

#include "common.h"
#include "shared/vector.h"
#include "town/scene/collection.h"

extern u8 *snowball_scoreboard_column_labels[];
extern void *snowball_scoreboard_row_label_pointer[];
extern void *snowball_banner_text_pointer[];
extern char snowball_total_score_text[4];
extern char old_snowball_total_score_text[4];
extern char snowball_round_score_text[][2];
struct TownCollectionSequence;

#define SNOWBALL_CURVE_STEP 4
#define SNOWBALL_CURVE_LIMIT 256

/* SnowballTargetBody.target_state */
enum SnowballTargetState {
    SNOWBALL_TARGET_APPEARS = 0,
    SNOWBALL_TARGET_STANDS = 1,
    SNOWBALL_TARGET_HIT = 0x20,
    SNOWBALL_TARGET_REBOUND = 0x21,
    SNOWBALL_TARGET_HIT_FADES = 0x22,
    SNOWBALL_TARGET_LEAVES = 0x100, /* not hit when the round is over */
    SNOWBALL_TARGET_FADES = 0x101,
    SNOWBALL_TARGET_REMOVED = 0xFFF
};

/* The target creator retains the sequence. Its hit test sets flags bit zero,
 * and the target updater launches the sprite and advances the fade. */
typedef struct SnowballTargetBody {
    struct TownCollectionSequence *sequence;
    s16 target_state; /* enum SnowballTargetState */
    s16 hit_fade_ticks;
    u16 flags;
} SnowballTargetBody;

/* SnowballTargetBody.flags controls whether a target scores or starts its hit animation. */
enum SnowballTargetFlag {
    SNOWBALL_TARGET_STRUCK = 1, /* Count the hit once and launch the standing target */
    /* Prevent the collision test from counting this target even when the struck bit is clear */
    SNOWBALL_TARGET_BLOCK_SCORE = 2,
    SNOWBALL_TARGET_NO_SCORE_MASK = 3, /* Test both low bits before checking a target for another hit */
};

extern u8 snowball_actor_walk_frames[];
extern u8 snowball_actor_turn_frames[];
extern u8 snowball_actor_halt_frames[];
extern u8 snowball_actor_stride_frames[];
extern u8 snowball_actor_fadeout_frames[];
extern u8 snowball_actor_finish_frames[];
extern u8 snowball_actor_throw_frames[];

typedef UnsignedPair16 SnowballTargetPosition;

/* Eight target slots for each round, immediately before the column labels. */
extern SnowballTargetPosition snowball_target_spawn_positions[SNOWBALL_ROUND_COUNT][SNOWBALL_TARGET_COUNT];

extern struct CollisionBounds snowball_actor_collision_bounds;

struct MenuLineBody;
void old_snowball_show_tile_until_complete(struct MenuLineBody *panel);

struct TextGlyphBody;
void old_snowball_retire_text_on_completion(struct TextGlyphBody *text);
void old_snowball_fade_tile_on_completion(struct MenuLineBody *panel);

/* old_snowball_update_round_text.c */
void old_snowball_update_round_text(struct TextGlyphBody *text);

/* Callback entry points. */
void old_snowball_update_total_text(struct TextGlyphBody *text);

#define SNOWBALL_HIGH_HIT_THRESHOLD 7 /* Use the second sound from the seventh hit of each round. */

/* The scoreboard column index covers each round score and the final total. */
enum SnowballScoreColumn {
    SNOWBALL_LAST_ROUND = 7, /* Start clearing or summing the round scores at the last playable round */
    SNOWBALL_TOTAL_COLUMN = 8, /* Include the total after the eight individual scores when drawing the scoreboard */
};

/* The random index into hit_frame_choices or launch.frames picks a hit animation. */
#define SNOWBALL_LAUNCH_CHOICES 3 /* Animations that a launch draws from */

/* The round and total score texts start with packed, terminated digit strings. */
enum SnowballScoreText {
    SNOWBALL_ROUND_TEXT_ZERO = 0x30, /* Store a zero digit followed by a terminator in each round label */
    SNOWBALL_TOTAL_TEXT_ZERO = 0x3020, /* Store a space, the digit zero and two zero bytes in the total field */
};

/* The SnowballTargetBody sprite uses a common starting color for its fades. */
/* Set the target tint before fading a hit, a rebound or a target left standing */
#define SNOWBALL_TARGET_FADE_COLOR 0xA0A0A0

#endif
