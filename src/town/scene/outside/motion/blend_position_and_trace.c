#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/map_scene_data.h"
#include "shared/vector.h"

#include "shared/object_node.h"
/* Trace both people's X coordinates, blend their positions, then trace the resulting X and save the blended X and Y. */
void blend_position_and_trace(s32 first_person_id, s32 second_person_id, s32 blend_weight, s32 remaining_weight) {
    SignedPair16 first_point;
    SignedPair16 second_point;
    SignedPair16 blended_point;

    fetch_scene_position_xy(&first_point.x, first_person_id);
    town_scene_root->services->assert_printf(town_map_blend_position_trace_format, blend_position_first_vector_label,
                                             first_point.x);
    fetch_scene_position_xy(&second_point.x, second_person_id);
    town_scene_root->services->assert_printf(town_map_blend_position_trace_format, blend_position_second_vector_label,
                                             second_point.x);
    blend_point_2s_by_signed_weight(&first_point, &second_point, blend_weight, remaining_weight, &blended_point);
    town_scene_root->services->assert_printf(town_map_blend_position_trace_format, blend_position_result_vector_label,
                                             blended_point.x);
    town_scene_root->position->variables[TOWN_VAR_X] = blended_point.x;
    town_scene_root->position->variables[TOWN_VAR_Y] = blended_point.y;
}
