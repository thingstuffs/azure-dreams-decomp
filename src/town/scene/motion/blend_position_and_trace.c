#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/map_scene_data.h"
#include "shared/vector.h"

typedef void (*ReportValue)(const char *, const char *, s32);

#include "shared/object_node.h"
/* Blends s0 and s1 into s, reports their x values, and stores the result coordinates. */
void blend_position_and_trace(s32 first_input, s32 second_input, s32 blend_weight, s32 remaining_weight)
{
    ReportValue report;
    ReportValue report_3;
    ReportValue report_2;
    SignedPair16 s0;
    SignedPair16 s1;
    SignedPair16 s;
    TownResourceContext *root;
    const char *first_format;
    const char *second_format;
    const char *result_format;
    fetch_scene_position_xy(&s0.x, first_input);
    report = town_scene_root->services->assert_printf;
    first_format = town_map_blend_position_trace_format;
    report(first_format, blend_position_first_vector_label, s0.x);
    first_format = 0;
    fetch_scene_position_xy(&s1.x, second_input);
    report_3 = town_scene_root->services->assert_printf;
    second_format = town_map_blend_position_trace_format;
    report_3(second_format, blend_position_second_vector_label, s1.x);
    second_format = 0;
    blend_point_2s_by_signed_weight(&s0, &s1, blend_weight, remaining_weight, &s);
    report_2 = town_scene_root->services->assert_printf;
    result_format = town_map_blend_position_trace_format;
    report_2(result_format, blend_position_result_vector_label, s.x);
    root = town_scene_root;
    root->position->x = s.x;
    root->position->y = s.y;
}
