#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/data.h"
#include "town/scene/captured_selection_data.h"

/* The same steps as dev_report_kind_mode_sno: print kind, mode and scene number. It is a source of its own because the host's table
 * is one entry shorter in these builds, so print stands four bytes earlier. */
void print_selection_trace(s32 kind) {
    overlay_trace_methods->print(selection_trace_format, selection_trace_kind_label, kind);
    overlay_trace_methods->print(selection_trace_format, selection_trace_mode_label, scene_captured_mode);
    overlay_trace_methods->print(selection_trace_format, selection_trace_row_label, scene_captured_entry_index);
}
