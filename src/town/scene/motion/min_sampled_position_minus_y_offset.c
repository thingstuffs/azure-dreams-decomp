#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene/motion.h"
#include "town/scene/motion/offset_sample_data.h"

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 unkC;
    s32 unk10;
} UnkStruct;

extern s16 find_minimum_sampled_position(UnkStruct *, s32 *, s32);

/*
 * Copies the position with its stored Y offset subtracted and returns the minimum of two samples
 * using D_800CFD98.
 */
s16 min_sampled_position_minus_y_offset(ObjectPosition *source_record) {
    UnkStruct adjusted_position;

    adjusted_position.x = source_record->x.v;
    adjusted_position.y = source_record->y.v - source_record->velocity_y.v;
    adjusted_position.z = source_record->z.v;
    return find_minimum_sampled_position(&adjusted_position, &D_800CFD98[0], 2);
}
