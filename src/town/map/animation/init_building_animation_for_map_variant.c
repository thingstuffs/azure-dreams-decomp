#include "shared/object_node.h"
#include "town/map/animation.h"
#include "common.h"
#include "town/map.h"
#include "town/map/variant_data.h"

/* Start at tick zero. Animate one texture for every entry and a palette for 0x21.
 * Entries 0x26 through 0x28 animate a second texture and a palette too. */
void create_building_animation_for_map_variant(void) {
    ObjectNodeHeader *obj;
    BuildingSelectionHandlerBody *body;
    TownBuildingRecord *entry_table;
    u8 *variant_index;
    s32 entry_kind;

    obj = alloc_flagged_object_node(0);
    if (obj != NULL) {
        body = NODE_BODY(obj);
        entry_table = town_map_variants;
        variant_index = &town_map_variant;
        body->animation_tick = 0;
        entry_kind = body->selection_kind = entry_table[variant_index[body->animation_tick]].tile_entry;

        switch (entry_kind) {
        case 0x26:
        case 0x27:
        case 0x28:
            obj->update_callback = update_building_texture_and_palette;
            break;
        case 0x21:
            obj->update_callback = update_building_texture_frame;
            break;
        default:
            obj->update_callback = update_building_animation_frame;
            break;
        }
    }
}
