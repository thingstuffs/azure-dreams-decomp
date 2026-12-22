#ifndef TOWN_DEVKIT_PAGE_TRACE_METHODS_DATA_H
#define TOWN_DEVKIT_PAGE_TRACE_METHODS_DATA_H

#include "common.h"
#include "town/devkit/host_services.h"
#include "shared/town_lookup_data.h"

extern DevkitServiceTable *devkit_page_trace_methods;

extern u8 devkit_trace_kind_format[];
extern u8 devkit_trace_source_kind_label[];
extern u8 devkit_trace_copied_kind_label[];
extern u8 devkit_trace_location_format[];
extern u8 devkit_trace_source_filename[];
extern u8 devkit_page_ov_work_source_kind_label[];
extern u8 devkit_page_ov_work_target_kind_label[];
extern u8 devkit_page_ov_work_location_format[];
extern u8 devkit_page_ov_work_source_filename[];
typedef struct {
    s32 value;
    u8 pad04[8];
} IntGlobal;

extern IntGlobal devkit_copied_overlay_work_kind;
extern TownLookupList devkit_kseg1_callback_lookup_bytes[4];

#endif
