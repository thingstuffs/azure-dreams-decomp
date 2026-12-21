#include "town/devkit/page_trace_methods_data.h"
#include "common.h"
#include "town/devkit.h"

/* Copies the incoming overlay state to the devkit overlay page and logs the kind from both copies. */
void dev_copy_overlay_work_and_trace_48(DevkitSelectionWork *p) {
    u8 *kind_format;
    DevkitServiceTable *services;

    /* Keeping the page-relative operands avoids holding the work address across the trace calls. */
    devkit_overlay_page.selection_work = *p;
    kind_format = devkit_overlay_page.prefix + 0x144;
    services = devkit_overlay_page.selection_work.services;
    services->print(kind_format, devkit_page_ov_work_source_kind_label, p->kind);
    services = devkit_overlay_page.selection_work.services;
    services->print(kind_format, devkit_page_ov_work_target_kind_label,
                    devkit_overlay_page.selection_work.kind);
    services = devkit_overlay_page.selection_work.services;
    services->print(devkit_page_ov_work_location_format, devkit_page_ov_work_source_filename, 0x30);
    services = devkit_overlay_page.selection_work.services;
    services->flush(0);
}
