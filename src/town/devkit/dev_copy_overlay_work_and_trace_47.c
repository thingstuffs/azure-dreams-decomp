#include "town/devkit/page_trace_methods_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Copies the scene record to the overlay work, prints both kinds and marks line 47 of the source file that
 * devkit_trace_source_filename names. */
void dev_copy_overlay_work_and_trace_47(OvWork *source) {
    devkit_scene_overlay_work = *source;

    devkit_runtime_methods->print(devkit_trace_kind_format, devkit_trace_source_kind_label, source->kind);
    devkit_runtime_methods->print(devkit_trace_kind_format, devkit_trace_copied_kind_label,
                                  devkit_scene_overlay_work.kind);
    devkit_runtime_methods->print(devkit_trace_location_format, devkit_trace_source_filename, 0x2F);
}
