#ifndef DUNGEON_ENGINE_SCREEN_EFFECTS_H
#define DUNGEON_ENGINE_SCREEN_EFFECTS_H
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/animation_views.h"

/* The spark constructors set a 32 by 32 copy and a displacement of (1, 0).
 * The screen copy bounds both rectangles before queuing the move. */
typedef struct RectangleCopy {
    s16 width;
    s16 height;
    s16 delta_x;
    s16 delta_y;
} RectangleCopy;

typedef struct MotionRecord {
    /* PAD: Bytes 0x08-0x2F, 0x32-0x35 keep the body layout. Nothing uses them after the node is cleared. */
    RectangleCopy copy;
    u8 pad_08[0x28];
    s16 speed;          /* 0x30 */
    u8 pad_32[4];
    s16 direction;      /* 0x36 */
} MotionRecord;

/* A ring spark stores its screen copy and ticks left. It expires early if the signed integer X and Y velocities sum
 * to a value between -3 and 3. */
typedef struct RingSparkBody {
    /* PAD: Bytes 0x08-0x2F keep the body layout. Nothing uses them after the node is cleared. */
    RectangleCopy copy;
    u8 pad_08[0x28];
    u16 ticks_left;
} RingSparkBody;

/* One 32-byte face contains four position and normal indices and the
 * texture coordinates copied to the projected POLY_GT4. */
typedef struct ShadedModelQuad {
    u16 vertices[4];
    u32 uv0_clut;
    u32 uv1_tpage;
    u16 normals[4];
    u8 pad18[2];
    u16 uv2;
    u16 uv3;
    u8 type;
    s8 end;
} ShadedModelQuad;

/* The first three words of a model source select its face, position and normal arrays. */
typedef struct ShadedModel {
    ShadedModelQuad *quads;
    struct PackedQuadVertex *positions;
    struct SVECTOR *normals;
} ShadedModel;

/* A 16-byte model slot: the model draw reads the model, and the slot's selectors follow entries to 22-byte
 * animation entries. The nine-effect launcher assigns one per child (linked_homing_part_animation_slots) and the
 * impact chain one per link (owner_following_chain_sources). */
typedef struct LauncherAnimationSlot {
    ShadedModel model;
    AnimEntry *entries;
} LauncherAnimationSlot;

struct ObjectPosition;
struct SpriteFrameState;
void transform_shade_and_queue_model_quads(MATRIX *piece_matrix, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite, s16 depth_bias);

#endif
