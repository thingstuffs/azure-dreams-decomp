#include "shared/object_node.h"
#include "town/map/animation.h"
#include "common.h"
#include "town/map.h"
#include "town/map/variant_data.h"

/* Initialize the object's selection and assign a handler based on the selected entry's kind. */
void initialize_building_selection_handler(void) {
    ObjectNodeHeader *obj;
    BuildingSelectionHandlerBody *body;
    TownMapVariantRecord *entry_table;
    u8 *entry_indices;
    TownMapVariantRecord *entry;
    u8 entry_index;
    s32 entry_kind;

    obj = allocate_flagged_object_node(0);
    if (obj != 0) {
        body = NODE_BODY(obj);
        entry_table = town_map_variants;
        entry_indices = &town_map_variant;
        body->animation_tick.s = 0;
        entry_index = entry_indices[body->animation_tick.s];
        entry = &entry_table[entry_index];
        entry_kind = (body->selection_kind = entry->entry_kind);

        if (entry_kind != 0x21) {
            if (entry_kind >= 0x21) {
                if (entry_kind < 0x29) {
                    if (entry_kind >= 0x26) {
                        obj->update_callback = advance_building_texture_and_palette;
                        return;
                    }
                }
            }
        } else {
            obj->update_callback = advance_building_texture_frame;
            return;
        }
        obj->update_callback = advance_building_animation_frame;
    }
}
