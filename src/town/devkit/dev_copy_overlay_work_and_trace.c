#include "town/devkit/page_trace_methods_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

typedef struct {
    s32 words00[2];
    s32 kind;
    s32 words0C[10];
} SceneRecord;

extern u8 D_807030AC[];

/* Copies the scene record to overlay work, reports both kinds, and marks sn_main.c line 47. */
void dev_copy_overlay_work_and_trace_47(s32 *p) {
    *(SceneRecord *)(D_807030AC - 0xC) = *(SceneRecord *)p;

    devkit_runtime_methods->print(devkit_trace_kind_format, devkit_trace_source_kind_label, ((SceneRecord *)p)->kind);
    devkit_runtime_methods->print(devkit_trace_kind_format, devkit_trace_copied_kind_label, devkit_copied_overlay_work_kind.value);
    devkit_runtime_methods->print(devkit_trace_location_format, devkit_trace_source_filename, 0x2F);
}
