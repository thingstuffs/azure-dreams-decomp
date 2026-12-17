#include "common.h"
#include "town/devkit/scene_selection.h"
#include "town/devkit.h"
#include "town/devkit/list_methods_data.h"

typedef void (*TownCallback)(void *, void *, s32);

#include "town/data.h"

/* Reports the supplied kind and the stored mode and scene number (sno). */
void dev_report_kind_mode_sno_alt(s32 kind) {
    u8 *callback_data = devkit_report_key_value_format;
    TownCallback callback;

    callback = devkit_list_methods[0]->func68;
    callback(callback_data, devkit_report_kind_label, kind);
    callback = devkit_list_methods[0]->func68;
    callback(callback_data, devkit_report_mode_label, devkit_scene_mode);
    callback = devkit_list_methods[0]->func68;
    callback(callback_data, devkit_report_scene_number_label, devkit_scene_list_length);
}
