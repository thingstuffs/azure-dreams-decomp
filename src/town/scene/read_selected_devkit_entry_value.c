/* The same code as func_80881478, linked at another address. */
#include "town/devkit/shop_selection_data.h"
#include "town/devkit/scene_selection.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit/flag_test_imports.h"



/* Read the selected table value between mode-one setup and completion calls. */
s32 read_selected_devkit_entry_value(void) {
    s32 entry_value;
    s32 entry_index;

    func_80700894(1);
    entry_index = devkit_scene_list_length;
    entry_value = D_80700734[entry_index].steps[0].value;
    post_slot_ready_code(entry_index, 1);
    dev_report_kind_mode_sno_alt(1);
    return entry_value;
}
