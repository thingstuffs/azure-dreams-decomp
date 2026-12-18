#include "town/shop/item.h"
#include "town.h"
#include "common.h"
#include "engine/resource.h"

/* Allocates and initializes an object, releasing it if initialization fails. */
void *allocate_and_initialize_shop_object(DungeonItemEntry *item) {
    void *allocated_object;
    void *result_object;

    allocated_object = allocate_node_body(0x100);
    result_object = allocated_object;
    if (allocated_object != 0) {
        result_object = allocated_object;
        if (format_item_value_and_flag_marker(allocated_object, item) == 0) {
            flag_object_for_removal(allocated_object);
            result_object = 0;
        }
    }
    return result_object;
}
