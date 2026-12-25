#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/data.h"
#include "town/scene/captured_selection_data.h"

/* The same steps as dev_report_kind_mode_sno: print kind, mode and scene number. It is a source of its own because the host's table
 * is one entry shorter in these builds, so print stands four bytes earlier. */
void print_scene_sequence_number_sno(s32 kind)
{
    overlay_trace_methods->print(scene_sno_trace_format, scene_sno_trace_kind_label, kind);
    overlay_trace_methods->print(scene_sno_trace_format, scene_sno_trace_flags_label, scene_captured_flags);
    overlay_trace_methods->print(scene_sno_trace_format, scene_sno_trace_value_label, scene_captured_value);
}
