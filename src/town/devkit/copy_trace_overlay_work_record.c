#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Development diagnostics for the overlay work record. */

extern OvWork devkit_overlay_work_record;            /* ov_work */
extern char devkit_ov_work_kind_format[];            /* Label and integer format. */
extern char devkit_ov_work_source_kind_label[];            /* Label for the source kind. */
extern char devkit_ov_work_target_kind_label[];            /* Label for the copied kind. */
extern char devkit_ov_work_location_format[];            /* Format for a source-location trace. */
extern char devkit_ov_work_source_filename[];            /* Source filename for the trace. */

/* Copy the overlay work record, trace both kind fields and log the original source location. */
void copy_and_trace_overlay_work_record(OvWork *p) {
    devkit_overlay_work_record = *p;
    devkit_trace_methods->print(devkit_ov_work_kind_format, devkit_ov_work_source_kind_label, p->kind);
    devkit_trace_methods->print(devkit_ov_work_kind_format, devkit_ov_work_target_kind_label, devkit_overlay_work_record.kind);
    devkit_trace_methods->print(devkit_ov_work_location_format, devkit_ov_work_source_filename, 48);
}
