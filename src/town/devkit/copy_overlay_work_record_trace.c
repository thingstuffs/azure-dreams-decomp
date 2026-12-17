#include "common.h"
#include "town/devkit/work_trace_data.h"
#include "town/devkit.h"
#include "town/data.h"

/* Overlay work diagnostics in the scene-test image linked at zero.
 * The trace also appears in the devkit image linked at 0x80700000. */

/* Copy the overlay work record, trace both kind fields, log the source location and flush the trace. */
void copy_overlay_work_record_trace(OvWork *p) {
    overlay_work_state = *p;
    overlay_trace_methods->print(overlay_trace_kind_format, overlay_trace_source_kind_label, p->kind);
    overlay_trace_methods->print(overlay_trace_kind_format, overlay_trace_copied_kind_label, overlay_work_state.kind);
    overlay_trace_methods->print(overlay_trace_location_format, overlay_trace_source_filename, 47);
    overlay_trace_methods->flush(0);
}
