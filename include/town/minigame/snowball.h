#ifndef TOWN_MINIGAME_SNOWBALL_H
#define TOWN_MINIGAME_SNOWBALL_H

#include "common.h"
#include "shared/vector.h"

extern void *snowball_scoreboard_column_labels[];
extern void *snowball_scoreboard_row_label_pointer[];
extern void *snowball_banner_text_pointer[];
extern char snowball_total_score_text[4];
extern char old_snowball_total_score_text[4];
extern char snowball_round_score_text[][2];
struct TownCollectionSequence;

/* SnowballTargetBody.mode */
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
    s16 mode; /* enum SnowballTargetState */
    s16 timer;
    u16 flags;
} SnowballTargetBody;

extern u8 snowball_actor_walk_frames[];
extern u8 snowball_actor_turn_frames[];
extern u8 snowball_actor_halt_frames[];
extern u8 snowball_actor_stride_frames[];
extern u8 snowball_actor_fadeout_frames[];
extern u8 snowball_actor_finish_frames[];
extern u8 snowball_actor_throw_frames[];

typedef UnsignedPair16 SnowballTargetPosition;

/* Eight target slots for each round, immediately before the column labels. */
extern SnowballTargetPosition snowball_target_spawn_positions[8][8];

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

#endif
