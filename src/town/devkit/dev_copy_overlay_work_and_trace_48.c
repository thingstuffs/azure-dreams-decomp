#include "town/devkit/page_trace_methods_data.h"
#include "common.h"
#include "town/devkit.h"

/* Copies the incoming overlay state to the devkit overlay page and logs the kind from both copies. */
void dev_copy_overlay_work_and_trace_48(OvWork *p) {
    u8 *kind_format;
    DevkitServiceTable *services;

    /* Keeping the page-relative operands avoids holding the work address across the trace calls. */
    *(OvWork *)(devkit_overlay_page + 0xF40) = *p;
    kind_format = devkit_overlay_page + 0x144;
    services = ((OvWork *)(devkit_overlay_page + 0xF40))->services;
    services->print(kind_format, devkit_page_ov_work_source_kind_label, p->kind);
    services = ((OvWork *)(devkit_overlay_page + 0xF40))->services;
    services->print(kind_format, devkit_page_ov_work_target_kind_label,
                    ((OvWork *)(devkit_overlay_page + 0xF40))->kind);
    services = ((OvWork *)(devkit_overlay_page + 0xF40))->services;
    services->print(devkit_page_ov_work_location_format, devkit_page_ov_work_source_filename, 0x30);
    services = ((OvWork *)(devkit_overlay_page + 0xF40))->services;
    services->flush(0);
}
