#include "common.h"
#include "town/devkit/work_trace_data.h"
#include "town/devkit.h"
#include "town/data.h"

/* Development diagnostics for the overlay work record. */

/* Copy the overlay work record, trace both kind fields and log the original source location. */
void copy_and_trace_overlay_work_record(OvWork *source) {
    devkit_overlay_work_record = *source;
    devkit_trace_methods->print(devkit_ov_work_kind_format, devkit_ov_work_source_kind_label, source->kind);
    devkit_trace_methods->print(devkit_ov_work_kind_format, devkit_ov_work_target_kind_label, devkit_overlay_work_record.kind);
    devkit_trace_methods->print(devkit_ov_work_location_format, devkit_ov_work_source_filename, 48);
}
