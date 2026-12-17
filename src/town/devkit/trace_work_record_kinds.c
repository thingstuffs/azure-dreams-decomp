#include "common.h"
#include "town/devkit/work_trace_data.h"
#include "town/devkit.h"
#include "town/devkit/page_trace_methods_data.h"

/* Overlay work diagnostics in the uncached devkit image at TOWN +0x8395EC.
 * The trace also appears in the devkit image linked at 0x80700000. */

/* Copy the overlay work record, trace both kind fields, log the source location and flush the trace. */
void trace_work_record_kinds(OvWork *p) {
    devkit_kseg1_overlay_work_record = *p;
    devkit_page_trace_methods->print(sn_main_value_format, devkit_kseg1_ov_work_source_kind_label, p->kind);
    devkit_page_trace_methods->print(sn_main_value_format, devkit_kseg1_ov_work_target_kind_label, devkit_kseg1_overlay_work_record.kind);
    devkit_page_trace_methods->print(devkit_kseg1_ov_work_location_format, devkit_kseg1_ov_work_source_filename, 48);
    devkit_page_trace_methods->flush(0);
}
