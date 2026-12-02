#ifndef TOWN_DEVKIT_PAGE_TRACE_METHODS_DATA_H
#define TOWN_DEVKIT_PAGE_TRACE_METHODS_DATA_H

#include "common.h"

/* Callback table in the KSEG1-linked town devkit image. */
typedef struct {
    u8 pad64[0x64];
    void (*print)(char *format, char *name, s32 value);
    u8 pad68[4];
    void (*flush)(s32 mode);
    void (*callback70)(s32);
} DevkitPageTraceMethods;

extern DevkitPageTraceMethods *devkit_page_trace_methods;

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

typedef struct {
    u8 v[4];
} ValueList;

extern IntGlobal devkit_copied_overlay_work_kind;
extern ValueList devkit_kseg1_callback_lookup_bytes[4];

#endif
