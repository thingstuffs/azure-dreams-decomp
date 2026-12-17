#ifndef TOWN_DEVKIT_WORK_TRACE_DATA_H
#define TOWN_DEVKIT_WORK_TRACE_DATA_H

#include "town/devkit.h"

extern OvWork overlay_work_state;
extern char overlay_trace_kind_format[];
extern char overlay_trace_source_kind_label[];
extern char overlay_trace_copied_kind_label[];
extern char overlay_trace_location_format[];
extern char overlay_trace_source_filename[];

extern OvWork devkit_overlay_work_record;
extern char devkit_ov_work_kind_format[];
extern char devkit_ov_work_source_kind_label[];
extern char devkit_ov_work_target_kind_label[];
extern char devkit_ov_work_location_format[];
extern char devkit_ov_work_source_filename[];

extern OvWork devkit_kseg1_overlay_work_record;
extern char sn_main_value_format[];
extern char devkit_kseg1_ov_work_source_kind_label[];
extern char devkit_kseg1_ov_work_target_kind_label[];
extern char devkit_kseg1_ov_work_location_format[];
extern char devkit_kseg1_ov_work_source_filename[];

#endif
