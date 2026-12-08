#include "common.h"
#include "town/player/coordinates.h"
#include "town/map.h"
#include "town/player/position.h"
#include "town/scene/corrected_probe_samples_data.h"
#include "town/scene/motion/offset_queries.h"

s16 select_lowest_corrected_probe(IntVector3 *origin, Vec4i *items, s32 count, struct TownVec **best_item,
                                  s32 best_value, struct TownVec *initial_item);

/* Selects the smaller position query result, capped at 64, and writes its associated value. */
s16 query_capped_surface_height(ObjectPosition *position, struct TownVec **out_value) {
    TownPositionQueryScratch local_pos;
    struct TownVec *query_value;
    ObjectPosition *motion;
    struct TownVec **query_value_ptr;
    s32 result;
    s16 min_result;
    s16 candidate_result;

    motion = &town_collision_motion;
    query_value_ptr = &query_value;
    local_pos.x = position->x.v;
    local_pos.y = position->y.v;
    local_pos.z = position->z.v - motion->velocity_z.v;
    min_result = find_min_qualifying_plane_height_at(&local_pos, query_value_ptr);
    *out_value = query_value;
    local_pos.x = position->x.v;
    local_pos.y = position->y.v;
    local_pos.z = position->z.v - motion->velocity_z.v;
    candidate_result = select_lowest_corrected_probe((IntVector3 *)&local_pos, town_corrected_probe_samples, 4, query_value_ptr, min_result,
                                                     *out_value);
    if (candidate_result < min_result) {
        min_result = candidate_result;
        *out_value = query_value;
    }
    if (min_result >= 64) {
        min_result = 64;
    }
    result = min_result;
    return result;
}

/* MECHANISM: A 24-byte escaping record at sp+0x18 followed by the sibling
   output local at sp+0x30 creates retail's 0x50 frame.  The global height
   base and output-local address remain live across both external calls.
   A kept named return value prevents the final sign extension sinking. */
