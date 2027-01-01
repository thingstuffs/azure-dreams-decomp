#include "common.h"
#include "town/devkit.h"
#include "town/data.h"
#include "town/devkit/shop_selection_data.h"

/* Print the supplied kind, the current mode and the selected row index (sno). */
void dev_report_kind_mode_sno(s32 kind) {
    devkit_runtime_methods->print(devkit_shop_report_value_format, devkit_shop_report_kind_label, kind);
    devkit_runtime_methods->print(devkit_shop_report_value_format, devkit_shop_report_mode_label,
                                  devkit_shop_selection);
    devkit_runtime_methods->print(devkit_shop_report_value_format, sno_label, devkit_selected_shop_row);
}
