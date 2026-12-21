#ifndef DUNGEON_MONSTER_GLACIER_PROJECTED_DEPTH_H
#define DUNGEON_MONSTER_GLACIER_PROJECTED_DEPTH_H

#include "common.h"
#include "shared/entity.h"

/* update_glacier_actor_behavior initializes this body and installs
 * apply_relative_projected_depth to track depth against a reference position. */
typedef struct GlacierProjectedDepthBody {
    /* PAD: Bytes 0x00-0x1B, 0x1E-0x27 keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x1C];
    u16 facing;
    u8 pad_1E[0xA];
    ObjectPosition *reference_position;
} GlacierProjectedDepthBody;

struct ObjectNodeHeader;
struct ObjectPosition;
void initialize_depth_sprite_object(struct ObjectNodeHeader *object, void *state_value, struct ObjectPosition *source_params);

struct SpriteFrameState;
void apply_relative_projected_depth(GlacierProjectedDepthBody *effect, ObjectPosition *position,
                                    struct SpriteFrameState *sprite);
void D_80170A0C(GlacierProjectedDepthBody *effect, ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
