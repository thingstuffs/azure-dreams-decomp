#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/data.h"

/* Clear each repeat flag. Clear its target if scene_dependency_ids[1] is off, otherwise set it if the source is
 * set. Then clear the source. */
void update_flag_dependencies_and_clear_sources(const TownFlagDependency *records, s32 record_count) {
    s32 index;

    if (records == NULL) {
        return;
    }
    for (index = 0; index < record_count; index++) {
        clear_script_flag_bit(records[index].repeat_flag);
        if (get_script_flag_mask(scene_dependency_ids[1]) == 0) {
            clear_script_flag_bit(records[index].target_flag);
        } else if (get_script_flag_mask(records[index].source_flag) != 0) {
            set_script_flag_bit(records[index].target_flag);
        }
        clear_script_flag_bit(records[index].source_flag);
    }
}
