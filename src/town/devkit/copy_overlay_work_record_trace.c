#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Overlay work diagnostics in the scene-test image linked at zero.
 * The trace also appears in the devkit image linked at 0x80700000. */

extern OvWork overlay_work_state;            /* overlay_work_state */
extern char overlay_trace_kind_format[];            /* Label and integer format. */
extern char overlay_trace_source_kind_label[];            /* Label for the source kind. */
extern char overlay_trace_copied_kind_label[];            /* Label for the copied kind. */
extern char overlay_trace_location_format[];            /* Format for a source-location trace. */
extern char overlay_trace_source_filename[];            /* Source filename for the trace. */

/* Copy the overlay work record, trace both kind fields, log the source location and flush the trace. */
void copy_overlay_work_record_trace(OvWork *p) {
    overlay_work_state = *p;
    overlay_trace_methods->print(overlay_trace_kind_format, overlay_trace_source_kind_label, p->kind);
    overlay_trace_methods->print(overlay_trace_kind_format, overlay_trace_copied_kind_label, overlay_work_state.kind);
    overlay_trace_methods->print(overlay_trace_location_format, overlay_trace_source_filename, 47);
    overlay_trace_methods->flush(0);
}
