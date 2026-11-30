#ifndef DUNGEON_OVL_190C800_H
#define DUNGEON_OVL_190C800_H
#include "common.h"
#include "slus/data.h"
/* The retail matrix-stack calls pass extra words through K&R declarations. */
#define PushMatrix __sdk_PushMatrix
#define PopMatrix __sdk_PopMatrix
#include "sdk/libgte.h"
#undef PushMatrix
#undef PopMatrix
#include "m2c_compat.h"
#include "shared/scratchpad.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "shared/vector.h"
/* cfail-repair: tf7-phase1-cache-v3 */

typedef struct { s32 w[4]; } Blk16;
typedef struct { s32 w[2]; } Blk8;
/* Draws a transformed sprite as horizontally displaced scanline quads. */


/* Draws at a page-adjusted position with clipping commands and an optional black rectangle.
 * Keeping the page pointer live across setup and spelling the sign extension as one expression
 * reproduce the retail allocation and call-argument order. */
void PushMatrix();
void PopMatrix();
struct OrbChildEffect;
void render_rotated_effect_quads(SignedPair16 *screen_pos, struct OrbChildEffect *effect, u32 *ordering_tag, u32 draw_mode);
void draw_effect_and_restore_clip(struct OrbChildEffect *draw_data, RECT *clip_rect, SignedPair16 *screen_pos, u16 clear_rect, s16 draw_param);
#endif
