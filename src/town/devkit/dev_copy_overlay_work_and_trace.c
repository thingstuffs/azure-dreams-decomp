#include "town/devkit/page_trace_methods_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Copies the scene record to overlay work, reports both kinds, and marks sn_main.c line 47. */
void dev_copy_overlay_work_and_trace_47(OvWork *p) {
    *(OvWork *)(devkit_scene_list_owner - 3) = *p;

    devkit_runtime_methods->print(devkit_trace_kind_format, devkit_trace_source_kind_label, p->kind);
    devkit_runtime_methods->print(devkit_trace_kind_format, devkit_trace_copied_kind_label, devkit_copied_overlay_work_kind.value);
    devkit_runtime_methods->print(devkit_trace_location_format, devkit_trace_source_filename, 0x2F);
}
