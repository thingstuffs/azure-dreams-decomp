#include "common.h"
#include "town/devkit/page_trace_methods_data.h"
#include "town/devkit.h"



/* Returns the index of the callback value or the table's zero terminator. */
s32 find_callback_value_index(void)
{
    TownLookupList values;
    s32 callback_value;
    s32 index;

    values = devkit_kseg1_callback_lookup_bytes[0];
    callback_value = devkit_kind_callback_owner[0]->query(11);
    for (index = 0; values.ids[index] != 0; index++) {
        if (values.ids[index] == callback_value) {
            break;
        }
    }
    return index;
}
